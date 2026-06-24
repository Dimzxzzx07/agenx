#ifndef AGENX_TASK_HPP
#define AGENX_TASK_HPP

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <nlohmann/json.hpp>

namespace agenx {

enum class TaskType {
    IMAGE_PROCESSING,
    DATA_SCRAPING,
    AI_INFERENCE,
    CUSTOM
};

enum class TaskStatus {
    PENDING,
    QUEUED,
    RUNNING,
    COMPLETED,
    FAILED,
    CANCELLED,
    RETRYING,
    ALL
};

struct Task {
    std::string id;
    std::string name;
    TaskType type;
    TaskStatus status;
    std::string pipelineYaml;
    std::map<std::string, std::string> params;
    std::map<std::string, std::string> labels;
    std::vector<std::string> dependencies;
    std::string assignedNode;
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point startedAt;
    std::chrono::system_clock::time_point completedAt;
    std::string errorMessage;
    int retryCount;
    int maxRetries;
    std::vector<std::string> logs;
    std::map<std::string, std::string> metadata;
    
    nlohmann::json toJson() const;
    static Task fromJson(const nlohmann::json& j);
    
    std::string statusToString() const;
    static TaskStatus stringToStatus(const std::string& s);
    std::string typeToString() const;
    static TaskType stringToType(const std::string& s);
};

}

#endif