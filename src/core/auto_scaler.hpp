#ifndef AGENX_AUTO_SCALER_HPP
#define AGENX_AUTO_SCALER_HPP

#include <string>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

#include "cluster.hpp"
#include "event_bus.hpp"

namespace agenx {

struct AutoScaleConfig {
    bool enabled;
    int minNodes;
    int maxNodes;
    double cpuThreshold;
    double memoryThreshold;
    int scaleUpCooldown;
    int scaleDownCooldown;
    int checkInterval;
};

class AutoScaler {
public:
    AutoScaler() = default;
    ~AutoScaler() = default;
    
    bool initialize(ClusterManager* cluster, EventBus* eventBus);
    void shutdown();
    
    void setEnabled(bool enabled);
    bool isEnabled() const;
    
    void setConfig(const AutoScaleConfig& config);
    AutoScaleConfig getConfig() const;
    
private:
    ClusterManager* cluster_{nullptr};
    EventBus* eventBus_{nullptr};
    
    AutoScaleConfig config_{
        true, 1, 10, 70.0, 80.0, 60, 120, 10
    };
    
    std::atomic<bool> running_{false};
    std::atomic<bool> enabled_{true};
    mutable std::mutex scalerMutex_;
    std::thread scalerThread_;
    std::chrono::system_clock::time_point lastScaleUp_;
    std::chrono::system_clock::time_point lastScaleDown_;
    
    void scalerLoop();
    void evaluateAndScale();
    void scaleUp(int count);
    void scaleDown(int count);
    void spawnNode();
    void terminateNode(const std::string& nodeId);
};

}

#endif