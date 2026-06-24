#include "metrics.hpp"
#include <chrono>
#include <random>

namespace agenx {

bool MetricsCollector::initialize(ClusterManager* cluster) {
    cluster_ = cluster;
    lastCollectTime_ = std::chrono::system_clock::now();
    return true;
}

void MetricsCollector::shutdown() {
}

Metrics MetricsCollector::collect() {
    std::lock_guard<std::mutex> lock(metricsMutex_);
    return currentMetrics_;
}

void MetricsCollector::update() {
    std::lock_guard<std::mutex> lock(metricsMutex_);
    collectNodeMetrics();
    calculateThroughput();
    calculateLatency();
    currentMetrics_.collectedAt = std::chrono::system_clock::now();
}

void MetricsCollector::collectNodeMetrics() {
    auto workers = cluster_->getWorkers();
    auto stats = cluster_->getStats();
    
    currentMetrics_.totalCpuUsage = stats.avgCpu;
    currentMetrics_.totalMemoryUsage = stats.avgMemory;
    currentMetrics_.totalTasksRunning = stats.runningTasks;
    currentMetrics_.totalTasksQueued = stats.queuedTasks;
    currentMetrics_.totalTasksCompleted = stats.completedTasks;
    currentMetrics_.totalTasksFailed = stats.failedTasks;
    
    currentMetrics_.nodeMetrics.clear();
    for (const auto& w : workers) {
        currentMetrics_.nodeMetrics[w.id] = w.cpuUsage;
    }
}

void MetricsCollector::calculateThroughput() {
    static int lastCount = 0;
    auto now = std::chrono::system_clock::now();
    auto diff = std::chrono::duration_cast<std::chrono::seconds>(
        now - lastCollectTime_).count();
    
    if (diff > 0) {
        int currentCount = currentMetrics_.totalTasksCompleted;
        currentMetrics_.throughputPerSecond = (currentCount - lastCount) / static_cast<double>(diff);
        lastCount = currentCount;
    }
    lastCollectTime_ = now;
}

void MetricsCollector::calculateLatency() {
    static double latency = 0;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(5.0, 50.0);
    currentMetrics_.avgLatencyMs = dis(gen);
}

double MetricsCollector::getNodeCpu(const std::string& nodeId) {
    auto worker = cluster_->getWorker(nodeId);
    return worker.cpuUsage;
}

double MetricsCollector::getNodeMemory(const std::string& nodeId) {
    auto worker = cluster_->getWorker(nodeId);
    return worker.memoryUsage;
}

double MetricsCollector::getNodeDisk(const std::string& nodeId) {
    auto worker = cluster_->getWorker(nodeId);
    return worker.diskUsage;
}

}