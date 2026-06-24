#include "engine.hpp"
#include <fstream>
#include <yaml-cpp/yaml.h>
#include <chrono>
#include <iostream>

namespace agenx {

Engine& Engine::getInstance() {
    static Engine instance;
    return instance;
}

bool Engine::initialize(const std::string& configPath) {
    std::lock_guard<std::mutex> lock(engineMutex_);
    
    if (running_) {
        return true;
    }
    
    try {
        YAML::Node config = YAML::LoadFile(configPath);
        
        cluster_ = std::make_unique<ClusterManager>();
        cluster_->loadConfig(config);
        
        shm_ = std::make_unique<SharedMemory>();
        shm_->initialize("agenx_shm", 1024 * 1024 * 100);
        
        ws_ = std::make_unique<WebSocketServer>();
        ws_->initialize(config["websocket"]["port"].as<int>(8081));
        
        metrics_ = std::make_unique<MetricsCollector>();
        metrics_->initialize(cluster_.get());
        
        scheduler_ = std::make_unique<Scheduler>();
        scheduler_->initialize(cluster_.get(), shm_.get());
        
        eventBus_ = std::make_unique<EventBus>();
        eventBus_->initialize();
        
        autoScaler_ = std::make_unique<AutoScaler>();
        autoScaler_->initialize(cluster_.get(), eventBus_.get());
        
        faultTolerance_ = std::make_unique<FaultTolerance>();
        faultTolerance_->initialize(cluster_.get(), scheduler_.get(), eventBus_.get());
        
        running_ = true;
        monitorThread_ = std::thread(&Engine::monitorLoop, this);
        
        eventBus_->publish(Event{
            EventType::SYSTEM_START,
            "system",
            "Engine initialized successfully",
            std::chrono::system_clock::now()
        });
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize engine: " << e.what() << std::endl;
        return false;
    }
}

void Engine::shutdown() {
    std::lock_guard<std::mutex> lock(engineMutex_);
    
    if (!running_) return;
    
    running_ = false;
    if (monitorThread_.joinable()) {
        monitorThread_.join();
    }
    
    eventBus_->publish(Event{
        EventType::SYSTEM_STOP,
        "system",
        "Engine shutting down",
        std::chrono::system_clock::now()
    });
    
    ws_->shutdown();
    shm_->cleanup();
    scheduler_->shutdown();
    autoScaler_->shutdown();
    faultTolerance_->shutdown();
    eventBus_->shutdown();
}

bool Engine::submitTask(const Task& task) {
    if (!running_) return false;
    return scheduler_->submitTask(task);
}

bool Engine::cancelTask(const std::string& taskId) {
    if (!running_) return false;
    return scheduler_->cancelTask(taskId);
}

bool Engine::retryTask(const std::string& taskId) {
    if (!running_) return false;
    return scheduler_->retryTask(taskId);
}

std::vector<Task> Engine::getTasks(TaskStatus status) {
    if (!running_) return {};
    return scheduler_->getTasks(status);
}

std::vector<Worker> Engine::getWorkers() {
    if (!running_) return {};
    return cluster_->getWorkers();
}

std::vector<NodeInfo> Engine::getClusterNodes() {
    if (!running_) return {};
    return cluster_->getAllNodes();
}

ClusterStats Engine::getClusterStats() {
    if (!running_) return ClusterStats{};
    return cluster_->getStats();
}

Metrics Engine::getMetrics() {
    if (!running_) return Metrics{};
    return metrics_->collect();
}

bool Engine::joinNode(const std::string& masterIp, int port) {
    if (!running_) return false;
    return cluster_->joinNode(masterIp, port);
}

bool Engine::labelNode(const std::string& nodeId, const std::string& key, const std::string& value) {
    if (!running_) return false;
    return cluster_->labelNode(nodeId, key, value);
}

void Engine::enableAutoScaling(bool enable) {
    if (!running_) return;
    autoScaler_->setEnabled(enable);
}

void Engine::enableFaultTolerance(bool enable) {
    if (!running_) return;
    faultTolerance_->setEnabled(enable);
}

std::string Engine::getVersion() {
    return "1.0.0";
}

EventBus& Engine::getEventBus() {
    return *eventBus_;
}

SharedMemory& Engine::getSharedMemory() {
    return *shm_;
}

WebSocketServer& Engine::getWebSocketServer() {
    return *ws_;
}

void Engine::monitorLoop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        processEvents();
        metrics_->update();
        
        auto stats = cluster_->getStats();
        shm_->write("cluster_stats", &stats, sizeof(stats));
        
        eventBus_->publish(Event{
            EventType::METRICS_UPDATE,
            "system",
            "Cluster metrics updated",
            std::chrono::system_clock::now()
        });
    }
}

void Engine::processEvents() {
    auto events = eventBus_->consume();
    for (const auto& event : events) {
        ws_->broadcast(event.toJson());
        shm_->write("latest_event", &event, sizeof(event));
    }
}

} 
