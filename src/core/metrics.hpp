#ifndef AGENX_METRICS_HPP
#define AGENX_METRICS_HPP

#include <string>
#include <vector>
#include <chrono>
#include <mutex>
#include <unordered_map>

#include "cluster.hpp"

namespace agenx {

struct Metrics {
    double totalCpuUsage;
    double totalMemoryUsage;
    double totalDiskUsage;
    int totalTasksRunning;
    int totalTasksQueued;
    int totalTasksCompleted;
    int totalTasksFailed;
    double avgLatencyMs;
    double throughputPerSecond;
    std::chrono::system_clock::time_point collectedAt;
    std::unordered_map<std::string, double> nodeMetrics;
};

class MetricsCollector {
public:
    MetricsCollector() = default;
    ~MetricsCollector() = default;
    
    bool initialize(ClusterManager* cluster);
    void shutdown();
    
    Metrics collect();
    void update();
    
    double getNodeCpu(const std::string& nodeId);
    double getNodeMemory(const std::string& nodeId);
    double getNodeDisk(const std::string& nodeId);
    
private:
    ClusterManager* cluster_{nullptr};
    Metrics currentMetrics_;
    mutable std::mutex metricsMutex_;
    std::chrono::system_clock::time_point lastCollectTime_;
    
    std::unordered_map<std::string, double> cpuHistory_;
    std::unordered_map<std::string, double> memoryHistory_;
    
    void collectNodeMetrics();
    void calculateThroughput();
    void calculateLatency();
};

}

#endif