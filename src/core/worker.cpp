#include "worker.hpp"
#include <nlohmann/json.hpp>

namespace agenx {

nlohmann::json Worker::toJson() const {
    nlohmann::json j;
    j["id"] = id;
    j["hostname"] = hostname;
    j["ip"] = ip;
    j["port"] = port;
    j["status"] = static_cast<int>(status);
    j["status_str"] = status == WorkerStatus::ONLINE ? "online" :
                      status == WorkerStatus::OFFLINE ? "offline" :
                      status == WorkerStatus::DEGRADED ? "degraded" : "joining";
    j["labels"] = labels;
    j["cpu_usage"] = cpuUsage;
    j["memory_usage"] = memoryUsage;
    j["disk_usage"] = diskUsage;
    j["current_tasks"] = currentTasks;
    j["max_tasks"] = maxTasks;
    j["last_heartbeat"] = std::chrono::duration_cast<std::chrono::seconds>(
        lastHeartbeat.time_since_epoch()).count();
    j["joined_at"] = std::chrono::duration_cast<std::chrono::seconds>(
        joinedAt.time_since_epoch()).count();
    return j;
}

Worker Worker::fromJson(const nlohmann::json& j) {
    Worker w;
    w.id = j["id"].get<std::string>();
    w.hostname = j["hostname"].get<std::string>();
    w.ip = j["ip"].get<std::string>();
    w.port = j["port"].get<int>();
    int s = j["status"].get<int>();
    w.status = static_cast<WorkerStatus>(s);
    if (j.contains("labels")) {
        w.labels = j["labels"].get<std::map<std::string, std::string>>();
    }
    w.cpuUsage = j["cpu_usage"].get<double>();
    w.memoryUsage = j["memory_usage"].get<double>();
    w.diskUsage = j["disk_usage"].get<double>();
    w.currentTasks = j["current_tasks"].get<int>();
    w.maxTasks = j["max_tasks"].get<int>();
    return w;
}

}