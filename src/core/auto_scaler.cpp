#include "auto_scaler.hpp"
#include <chrono>
#include <iostream>

namespace agenx {

bool AutoScaler::initialize(ClusterManager* cluster, EventBus* eventBus) {
    cluster_ = cluster;
    eventBus_ = eventBus;
    running_ = true;
    
    scalerThread_ = std::thread(&AutoScaler::scalerLoop, this);
    
    return true;
}

void AutoScaler::shutdown() {
    running_ = false;
    if (scalerThread_.joinable()) {
        scalerThread_.join();
    }
}

void AutoScaler::setEnabled(bool enabled) {
    enabled_ = enabled;
}

bool AutoScaler::isEnabled() const {
    return enabled_.load();
}

void AutoScaler::setConfig(const AutoScaleConfig& config) {
    std::lock_guard<std::mutex> lock(scalerMutex_);
    config_ = config;
}

AutoScaleConfig AutoScaler::getConfig() const {
    std::lock_guard<std::mutex> lock(scalerMutex_);
    return config_;
}

void AutoScaler::scalerLoop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(config_.checkInterval));
        if (enabled_) {
            evaluateAndScale();
        }
    }
}

void AutoScaler::evaluateAndScale() {
    auto stats = cluster_->getStats();
    auto workers = cluster_->getWorkers();
    
    double avgCpu = stats.avgCpu;
    double avgMemory = stats.avgMemory;
    int nodeCount = stats.onlineNodes;
    
    auto now = std::chrono::system_clock::now();
    
    if (avgCpu > config_.cpuThreshold || avgMemory > config_.memoryThreshold) {
        auto cooldown = std::chrono::duration_cast<std::chrono::seconds>(
            now - lastScaleUp_).count();
        if (cooldown > config_.scaleUpCooldown && nodeCount < config_.maxNodes) {
            int toAdd = std::min(2, config_.maxNodes - nodeCount);
            scaleUp(toAdd);
            lastScaleUp_ = now;
            
            eventBus_->publish(EventType::AUTO_SCALE, "auto_scaler",
                "Scaled up by " + std::to_string(toAdd) + " nodes");
        }
    } else if (avgCpu < config_.cpuThreshold / 2 && avgMemory < config_.memoryThreshold / 2) {
        auto cooldown = std::chrono::duration_cast<std::chrono::seconds>(
            now - lastScaleDown_).count();
        if (cooldown > config_.scaleDownCooldown && nodeCount > config_.minNodes) {
            int toRemove = std::min(1, nodeCount - config_.minNodes);
            scaleDown(toRemove);
            lastScaleDown_ = now;
            
            eventBus_->publish(EventType::AUTO_SCALE, "auto_scaler",
                "Scaled down by " + std::to_string(toRemove) + " nodes");
        }
    }
}

void AutoScaler::scaleUp(int count) {
    for (int i = 0; i < count; i++) {
        spawnNode();
    }
}

void AutoScaler::scaleDown(int count) {
    auto workers = cluster_->getWorkers();
    int toRemove = std::min(count, static_cast<int>(workers.size()));
    for (int i = 0; i < toRemove; i++) {
        if (!workers.empty()) {
            terminateNode(workers[i].id);
        }
    }
}

void AutoScaler::spawnNode() {
    Worker newWorker;
    newWorker.id = "node_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    newWorker.hostname = "auto-scaled-node";
    newWorker.ip = "127.0.0.1";
    newWorker.port = 9090 + std::rand() % 1000;
    newWorker.status = WorkerStatus::JOINING;
    newWorker.joinedAt = std::chrono::system_clock::now();
    newWorker.lastHeartbeat = newWorker.joinedAt;
    newWorker.maxTasks = 10;
    
    cluster_->registerNode(newWorker);
    
    std::this_thread::sleep_for(std::chrono::seconds(2));
    cluster_->updateNodeHeartbeat(newWorker.id);
}

void AutoScaler::terminateNode(const std::string& nodeId) {
    cluster_->unregisterNode(nodeId);
}

} 
