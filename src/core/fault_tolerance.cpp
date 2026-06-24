#include "fault_tolerance.hpp"
#include <chrono>
#include <iostream>

namespace agenx {

bool FaultTolerance::initialize(ClusterManager* cluster, Scheduler* scheduler, EventBus* eventBus) {
    cluster_ = cluster;
    scheduler_ = scheduler;
    eventBus_ = eventBus;
    running_ = true;
    
    monitorThread_ = std::thread(&FaultTolerance::monitorLoop, this);
    
    auto cb = eventBus_->subscribe([this](const Event& event) {
        if (event.type == EventType::NODE_LEAVE || event.type == EventType::NODE_HEALTH_CHANGE) {
            if (enabled_) {
                handleNodeFailure(event.source);
            }
        }
    });
    
    return true;
}

void FaultTolerance::shutdown() {
    running_ = false;
    if (monitorThread_.joinable()) {
        monitorThread_.join();
    }
}

void FaultTolerance::setEnabled(bool enabled) {
    enabled_ = enabled;
}

bool FaultTolerance::isEnabled() const {
    return enabled_.load();
}

void FaultTolerance::setFailoverStrategy(const std::string& strategy) {
    std::lock_guard<std::mutex> lock(ftMutex_);
    strategy_ = strategy;
}

std::string FaultTolerance::getFailoverStrategy() const {
    std::lock_guard<std::mutex> lock(ftMutex_);
    return strategy_;
}

void FaultTolerance::monitorLoop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(3));
        if (enabled_) {
            detectFailures();
        }
    }
}

void FaultTolerance::detectFailures() {
    auto nodes = cluster_->getAllNodes();
    auto workers = cluster_->getWorkers();
    
    std::unordered_map<std::string, bool> nodeStatus;
    for (const auto& w : workers) {
        nodeStatus[w.id] = true;
    }
    
    for (const auto& node : nodes) {
        if (node.status == "offline") {
            auto it = nodeStatus.find(node.nodeId);
            if (it == nodeStatus.end() || !it->second) {
                handleNodeFailure(node.nodeId);
                eventBus_->publish(EventType::FAULT_DETECTED, "fault_tolerance",
                    "Node " + node.nodeId + " detected as offline");
            }
        }
    }
}

void FaultTolerance::handleNodeFailure(const std::string& nodeId) {
    std::lock_guard<std::mutex> lock(ftMutex_);
    
    auto it = nodeFailureCount_.find(nodeId);
    if (it == nodeFailureCount_.end()) {
        nodeFailureCount_[nodeId] = 1;
    } else {
        nodeFailureCount_[nodeId]++;
    }
    
    auto tasks = scheduler_->getTasks(TaskStatus::RUNNING);
    std::vector<std::string> affectedTasks;
    
    for (const auto& task : tasks) {
        if (task.assignedNode == nodeId) {
            affectedTasks.push_back(task.id);
        }
    }
    
    if (!affectedTasks.empty()) {
        if (strategy_ == "migrate") {
            migrateTasks(nodeId, affectedTasks);
        } else if (strategy_ == "restart") {
            restartTasks(affectedTasks);
        } else {
            migrateTasks(nodeId, affectedTasks);
        }
        
        eventBus_->publish(EventType::FAULT_RECOVERED, "fault_tolerance",
            "Recovered " + std::to_string(affectedTasks.size()) + " tasks from node " + nodeId);
    }
}

void FaultTolerance::migrateTasks(const std::string& nodeId, const std::vector<std::string>& tasks) {
    for (const auto& taskId : tasks) {
        scheduler_->retryTask(taskId);
    }
}

void FaultTolerance::restartTasks(const std::vector<std::string>& tasks) {
    for (const auto& taskId : tasks) {
        scheduler_->retryTask(taskId);
    }
}

} 
