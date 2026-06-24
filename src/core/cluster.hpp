#ifndef AGENX_CLUSTER_HPP
#define AGENX_CLUSTER_HPP

#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <unordered_map>
#include <yaml-cpp/yaml.h>
#include <nlohmann/json.hpp>

#include "worker.hpp"
#include "task.hpp"

namespace agenx {

class ClusterManager {
public:
    ClusterManager() = default;
    ~ClusterManager() = default;
    
    bool loadConfig(const YAML::Node& config);
    void shutdown();
    
    bool registerNode(const Worker& worker);
    bool unregisterNode(const std::string& nodeId);
    bool updateNodeHeartbeat(const std::string& nodeId);
    bool labelNode(const std::string& nodeId, const std::string& key, const std::string& value);
    
    std::vector<Worker> getWorkers() const;
    std::vector<NodeInfo> getAllNodes() const;
    Worker getWorker(const std::string& nodeId) const;
    
    ClusterStats getStats() const;
    
    bool joinNode(const std::string& masterIp, int port);
    bool executeTaskOnNode(const Task& task, const std::string& nodeId);
    bool killTask(const std::string& taskId, const std::string& nodeId);
    
    void setMaster(bool isMaster);
    bool isMaster() const;
    
private:
    std::unordered_map<std::string, Worker> workers_;
    std::map<std::string, std::vector<std::string>> nodeTasks_;
    
    mutable std::mutex clusterMutex_;
    std::atomic<bool> running_{false};
    std::atomic<bool> master_{false};
    std::thread heartbeatThread_;
    
    std::string masterIp_;
    int masterPort_;
    int heartbeatInterval_;
    
    void heartbeatLoop();
    void checkNodeHealth();
    void broadcastNodeStatus();
};

}

#endif