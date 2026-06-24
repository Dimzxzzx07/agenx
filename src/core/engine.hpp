#ifndef AGENX_ENGINE_HPP
#define AGENX_ENGINE_HPP

#include <string>
#include <vector>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <functional>
#include <chrono>

#include "task.hpp"
#include "worker.hpp"
#include "scheduler.hpp"
#include "cluster.hpp"
#include "shared_memory.hpp"
#include "websocket.hpp"
#include "metrics.hpp"
#include "auto_scaler.hpp"
#include "fault_tolerance.hpp"
#include "event_bus.hpp"

namespace agenx {

class Engine {
public:
    static Engine& getInstance();
    bool initialize(const std::string& configPath);
    void shutdown();
    bool submitTask(const Task& task);
    bool cancelTask(const std::string& taskId);
    bool retryTask(const std::string& taskId);
    std::vector<Task> getTasks(TaskStatus status = TaskStatus::ALL);
    std::vector<Worker> getWorkers();
    std::vector<NodeInfo> getClusterNodes();
    ClusterStats getClusterStats();
    Metrics getMetrics();
    bool joinNode(const std::string& masterIp, int port);
    bool labelNode(const std::string& nodeId, const std::string& key, const std::string& value);
    void enableAutoScaling(bool enable);
    void enableFaultTolerance(bool enable);
    std::string getVersion();
    EventBus& getEventBus();
    SharedMemory& getSharedMemory();
    WebSocketServer& getWebSocketServer();
    
private:
    Engine() = default;
    ~Engine() = default;
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    std::unique_ptr<Scheduler> scheduler_;
    std::unique_ptr<ClusterManager> cluster_;
    std::unique_ptr<SharedMemory> shm_;
    std::unique_ptr<WebSocketServer> ws_;
    std::unique_ptr<MetricsCollector> metrics_;
    std::unique_ptr<AutoScaler> autoScaler_;
    std::unique_ptr<FaultTolerance> faultTolerance_;
    std::unique_ptr<EventBus> eventBus_;
    std::atomic<bool> running_{false};
    mutable std::mutex engineMutex_;
    std::thread monitorThread_;
    
    void monitorLoop();
    void processEvents();
};

}

#endif