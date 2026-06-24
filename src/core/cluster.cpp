#include "cluster.hpp"
#include <yaml-cpp/yaml.h>
#include <chrono>
#include <random>
#include <iostream>
#include <curl/curl.h>

namespace agenx {

bool ClusterManager::loadConfig(const YAML::Node& config) {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    masterIp_ = config["cluster"]["master_ip"].as<std::string>("127.0.0.1");
    masterPort_ = config["cluster"]["master_port"].as<int>(8080);
    heartbeatInterval_ = config["cluster"]["heartbeat_interval"].as<int>(5);
    
    running_ = true;
    heartbeatThread_ = std::thread(&ClusterManager::heartbeatLoop, this);
    
    Worker self;
    self.id = "node_" + std::to_string(std::random_device{}());
    self.hostname = config["node"]["hostname"].as<std::string>("localhost");
    self.ip = config["node"]["ip"].as<std::string>("127.0.0.1");
    self.port = config["node"]["port"].as<int>(9090);
    self.status = WorkerStatus::ONLINE;
    self.maxTasks = config["node"]["max_tasks"].as<int>(10);
    self.joinedAt = std::chrono::system_clock::now();
    self.lastHeartbeat = self.joinedAt;
    
    if (config["node"]["labels"]) {
        for (const auto& label : config["node"]["labels"]) {
            self.labels[label.first.as<std::string>()] = label.second.as<std::string>();
        }
    }
    
    workers_[self.id] = self;
    
    return true;
}

void ClusterManager::shutdown() {
    running_ = false;
    if (heartbeatThread_.joinable()) {
        heartbeatThread_.join();
    }
}

bool ClusterManager::registerNode(const Worker& worker) {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    if (workers_.find(worker.id) != workers_.end()) {
        return false;
    }
    
    workers_[worker.id] = worker;
    return true;
}

bool ClusterManager::unregisterNode(const std::string& nodeId) {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    auto it = workers_.find(nodeId);
    if (it == workers_.end()) {
        return false;
    }
    
    it->second.status = WorkerStatus::OFFLINE;
    workers_.erase(it);
    return true;
}

bool ClusterManager::updateNodeHeartbeat(const std::string& nodeId) {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    auto it = workers_.find(nodeId);
    if (it == workers_.end()) {
        return false;
    }
    
    it->second.lastHeartbeat = std::chrono::system_clock::now();
    it->second.status = WorkerStatus::ONLINE;
    return true;
}

bool ClusterManager::labelNode(const std::string& nodeId, const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    auto it = workers_.find(nodeId);
    if (it == workers_.end()) {
        return false;
    }
    
    it->second.labels[key] = value;
    return true;
}

std::vector<Worker> ClusterManager::getWorkers() const {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    std::vector<Worker> result;
    for (const auto& pair : workers_) {
        if (pair.second.status == WorkerStatus::ONLINE) {
            result.push_back(pair.second);
        }
    }
    return result;
}

std::vector<NodeInfo> ClusterManager::getAllNodes() const {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    std::vector<NodeInfo> result;
    for (const auto& pair : workers_) {
        NodeInfo info;
        info.nodeId = pair.second.id;
        info.hostname = pair.second.hostname;
        info.ip = pair.second.ip;
        info.port = pair.second.port;
        info.status = pair.second.status == WorkerStatus::ONLINE ? "online" : "offline";
        info.cpuLoad = pair.second.cpuUsage;
        info.memoryLoad = pair.second.memoryUsage;
        info.uptime = pair.second.joinedAt;
        info.labels = pair.second.labels;
        result.push_back(info);
    }
    return result;
}

Worker ClusterManager::getWorker(const std::string& nodeId) const {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    auto it = workers_.find(nodeId);
    if (it != workers_.end()) {
        return it->second;
    }
    return Worker{};
}

ClusterStats ClusterManager::getStats() const {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    ClusterStats stats;
    stats.totalNodes = workers_.size();
    stats.onlineNodes = 0;
    stats.offlineNodes = 0;
    
    double totalCpu = 0;
    double totalMemory = 0;
    
    for (const auto& pair : workers_) {
        if (pair.second.status == WorkerStatus::ONLINE) {
            stats.onlineNodes++;
            totalCpu += pair.second.cpuUsage;
            totalMemory += pair.second.memoryUsage;
        } else {
            stats.offlineNodes++;
        }
    }
    
    stats.totalCpu = totalCpu;
    stats.totalMemory = totalMemory;
    stats.avgCpu = stats.onlineNodes > 0 ? totalCpu / stats.onlineNodes : 0;
    stats.avgMemory = stats.onlineNodes > 0 ? totalMemory / stats.onlineNodes : 0;
    
    return stats;
}

bool ClusterManager::joinNode(const std::string& masterIp, int port) {
    masterIp_ = masterIp;
    masterPort_ = port;
    
    CURL* curl = curl_easy_init();
    if (!curl) return false;
    
    std::string url = "http://" + masterIp + ":" + std::to_string(port) + "/api/v1/nodes/join";
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    
    std::string body = "{\"node_id\":\"" + workers_.begin()->second.id + "\",\"ip\":\"" + 
                       workers_.begin()->second.ip + "\",\"port\":" + 
                       std::to_string(workers_.begin()->second.port) + "}";
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    
    return res == CURLE_OK;
}

bool ClusterManager::executeTaskOnNode(const Task& task, const std::string& nodeId) {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    auto it = workers_.find(nodeId);
    if (it == workers_.end() || it->second.status != WorkerStatus::ONLINE) {
        return false;
    }
    
    it->second.currentTasks++;
    it->second.runningTasks.push_back(task.id);
    nodeTasks_[task.id].push_back(nodeId);
    
    return true;
}

bool ClusterManager::killTask(const std::string& taskId, const std::string& nodeId) {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    auto it = workers_.find(nodeId);
    if (it == workers_.end()) {
        return false;
    }
    
    auto& tasks = it->second.runningTasks;
    for (auto iter = tasks.begin(); iter != tasks.end(); ++iter) {
        if (*iter == taskId) {
            tasks.erase(iter);
            it->second.currentTasks--;
            return true;
        }
    }
    return false;
}

void ClusterManager::setMaster(bool isMaster) {
    master_ = isMaster;
}

bool ClusterManager::isMaster() const {
    return master_.load();
}

void ClusterManager::heartbeatLoop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(heartbeatInterval_));
        
        checkNodeHealth();
        
        if (master_) {
            broadcastNodeStatus();
        }
    }
}

void ClusterManager::checkNodeHealth() {
    std::lock_guard<std::mutex> lock(clusterMutex_);
    
    auto now = std::chrono::system_clock::now();
    for (auto& pair : workers_) {
        auto diff = std::chrono::duration_cast<std::chrono::seconds>(
            now - pair.second.lastHeartbeat).count();
        if (diff > heartbeatInterval_ * 3) {
            pair.second.status = WorkerStatus::OFFLINE;
        }
    }
}

void ClusterManager::broadcastNodeStatus() {
    // Placeholder: could send status to all nodes via WebSocket or HTTP
    // For now, just log
    // std::cout << "Broadcasting node status..." << std::endl;
}

}