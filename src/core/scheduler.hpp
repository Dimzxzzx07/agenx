#ifndef AGENX_SCHEDULER_HPP
#define AGENX_SCHEDULER_HPP

#include <string>
#include <vector>
#include <queue>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <unordered_map>

#include "task.hpp"
#include "worker.hpp"
#include "cluster.hpp"
#include "shared_memory.hpp"

namespace agenx {

class Scheduler {
public:
    Scheduler() = default;
    ~Scheduler() = default;
    
    bool initialize(ClusterManager* cluster, SharedMemory* shm);
    void shutdown();
    
    bool submitTask(const Task& task);
    bool cancelTask(const std::string& taskId);
    bool retryTask(const std::string& taskId);
    
    std::vector<Task> getTasks(TaskStatus status);
    Task getTask(const std::string& taskId);
    
    void setStrategy(const std::string& strategy);
    
private:
    ClusterManager* cluster_{nullptr};
    SharedMemory* shm_{nullptr};
    
    std::unordered_map<std::string, Task> tasks_;
    std::queue<std::string> pendingQueue_;
    std::queue<std::string> retryQueue_;
    std::map<std::string, std::vector<std::string>> dependencies_;
    
    mutable std::mutex schedulerMutex_;
    std::condition_variable cv_;
    std::atomic<bool> running_{false};
    std::thread dispatchThread_;
    std::thread monitorThread_;
    
    std::string strategy_ = "round_robin";
    
    void dispatchLoop();
    void monitorLoop();
    void assignTask(const std::string& taskId);
    void updateTaskStatus(const std::string& taskId, TaskStatus status);
    std::string selectNode(const Task& task);
    bool executeTask(const Task& task, const std::string& nodeId);
    
    void loadBalancerRoundRobin(const Task& task);
    void loadBalancerLeastLoaded(const Task& task);
    void loadBalancerLabelAware(const Task& task);
};

}

#endif