#ifndef AGENX_WORKER_HPP
#define AGENX_WORKER_HPP

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <atomic>
#include <nlohmann/json.hpp>

namespace agenx {

enum class WorkerStatus {
    ONLINE,
    OFFLINE,
    DEGRADED,
    JOINING
};

struct Worker {
    std::string id;
    std::string hostname;
    std::string ip;
    int port;
    WorkerStatus status;
    std::map<std::string, std::string> labels;
    double cpuUsage;
    double memoryUsage;
    double diskUsage;
    int currentTasks;
    int maxTasks;
    std::chrono::system_clock::time_point lastHeartbeat;
    std::chrono::system_clock::time_point joinedAt;
    std::vector<std::string> runningTasks;
    std::vector<std::string> completedTasks;
    
    nlohmann::json toJson() const;
    static Worker fromJson(const nlohmann::json& j);
};

struct NodeInfo {
    std::string nodeId;
    std::string hostname;
    std::string ip;
    int port;
    std::string status;
    double cpuLoad;
    double memoryLoad;
    std::chrono::system_clock::time_point uptime;
    std::map<std::string, std::string> labels;
};

struct ClusterStats {
    int totalNodes;
    int onlineNodes;
    int offlineNodes;
    int totalTasks;
    int queuedTasks;
    int runningTasks;
    int completedTasks;
    int failedTasks;
    double avgCpu;
    double avgMemory;
    double totalCpu;
    double totalMemory;
};

}

#endif