#ifndef AGENX_FAULT_TOLERANCE_HPP
#define AGENX_FAULT_TOLERANCE_HPP

#include <string>
#include <atomic>
#include <thread>
#include <mutex>
#include <unordered_map>

#include "cluster.hpp"
#include "scheduler.hpp"
#include "event_bus.hpp"

namespace agenx {

class FaultTolerance {
public:
    FaultTolerance() = default;
    ~FaultTolerance() = default;
    
    bool initialize(ClusterManager* cluster, Scheduler* scheduler, EventBus* eventBus);
    void shutdown();
    
    void setEnabled(bool enabled);
    bool isEnabled() const;
    
    void setFailoverStrategy(const std::string& strategy);
    std::string getFailoverStrategy() const;
    
private:
    ClusterManager* cluster_{nullptr};
    Scheduler* scheduler_{nullptr};
    EventBus* eventBus_{nullptr};
    
    std::atomic<bool> running_{false};
    std::atomic<bool> enabled_{true};
    mutable std::mutex ftMutex_;
    std::thread monitorThread_;
    std::string strategy_ = "migrate";
    
    std::unordered_map<std::string, std::vector<std::string>> nodeTaskMap_;
    std::unordered_map<std::string, int> nodeFailureCount_;
    
    void monitorLoop();
    void detectFailures();
    void handleNodeFailure(const std::string& nodeId);
    void migrateTasks(const std::string& nodeId, const std::vector<std::string>& tasks);
    void restartTasks(const std::vector<std::string>& tasks);
};

}

#endif