#include "task.hpp"
#include <chrono>

namespace agenx {

nlohmann::json Task::toJson() const {
    nlohmann::json j;
    j["id"] = id;
    j["name"] = name;
    j["type"] = typeToString();
    j["status"] = statusToString();
    j["pipeline_yaml"] = pipelineYaml;
    j["params"] = params;
    j["labels"] = labels;
    j["dependencies"] = dependencies;
    j["assigned_node"] = assignedNode;
    j["created_at"] = std::chrono::duration_cast<std::chrono::seconds>(
        createdAt.time_since_epoch()).count();
    j["started_at"] = std::chrono::duration_cast<std::chrono::seconds>(
        startedAt.time_since_epoch()).count();
    j["completed_at"] = std::chrono::duration_cast<std::chrono::seconds>(
        completedAt.time_since_epoch()).count();
    j["error_message"] = errorMessage;
    j["retry_count"] = retryCount;
    j["max_retries"] = maxRetries;
    j["metadata"] = metadata;
    return j;
}

Task Task::fromJson(const nlohmann::json& j) {
    Task t;
    t.id = j["id"].get<std::string>();
    t.name = j["name"].get<std::string>();
    t.type = stringToType(j["type"].get<std::string>());
    t.status = stringToStatus(j["status"].get<std::string>());
    t.pipelineYaml = j["pipeline_yaml"].get<std::string>();
    if (j.contains("params")) {
        t.params = j["params"].get<std::map<std::string, std::string>>();
    }
    if (j.contains("labels")) {
        t.labels = j["labels"].get<std::map<std::string, std::string>>();
    }
    if (j.contains("dependencies")) {
        t.dependencies = j["dependencies"].get<std::vector<std::string>>();
    }
    if (j.contains("assigned_node")) {
        t.assignedNode = j["assigned_node"].get<std::string>();
    }
    t.retryCount = j["retry_count"].get<int>();
    t.maxRetries = j["max_retries"].get<int>();
    return t;
}

std::string Task::statusToString() const {
    switch (status) {
        case TaskStatus::PENDING: return "pending";
        case TaskStatus::QUEUED: return "queued";
        case TaskStatus::RUNNING: return "running";
        case TaskStatus::COMPLETED: return "completed";
        case TaskStatus::FAILED: return "failed";
        case TaskStatus::CANCELLED: return "cancelled";
        case TaskStatus::RETRYING: return "retrying";
        default: return "unknown";
    }
}

TaskStatus Task::stringToStatus(const std::string& s) {
    if (s == "pending") return TaskStatus::PENDING;
    if (s == "queued") return TaskStatus::QUEUED;
    if (s == "running") return TaskStatus::RUNNING;
    if (s == "completed") return TaskStatus::COMPLETED;
    if (s == "failed") return TaskStatus::FAILED;
    if (s == "cancelled") return TaskStatus::CANCELLED;
    if (s == "retrying") return TaskStatus::RETRYING;
    return TaskStatus::PENDING;
}

std::string Task::typeToString() const {
    switch (type) {
        case TaskType::IMAGE_PROCESSING: return "image_processing";
        case TaskType::DATA_SCRAPING: return "data_scraping";
        case TaskType::AI_INFERENCE: return "ai_inference";
        case TaskType::CUSTOM: return "custom";
        default: return "custom";
    }
}

TaskType Task::stringToType(const std::string& s) {
    if (s == "image_processing") return TaskType::IMAGE_PROCESSING;
    if (s == "data_scraping") return TaskType::DATA_SCRAPING;
    if (s == "ai_inference") return TaskType::AI_INFERENCE;
    return TaskType::CUSTOM;
}

}