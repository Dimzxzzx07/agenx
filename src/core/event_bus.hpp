#ifndef AGENX_EVENT_BUS_HPP
#define AGENX_EVENT_BUS_HPP

#include <string>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <functional>
#include <chrono>
#include <thread>
#include <unordered_map>
#include <nlohmann/json.hpp>

namespace agenx {

enum class EventType {
    NODE_JOIN,
    NODE_LEAVE,
    NODE_HEALTH_CHANGE,
    TASK_SUBMITTED,
    TASK_STARTED,
    TASK_COMPLETED,
    TASK_FAILED,
    TASK_CANCELLED,
    TASK_RETRY,
    METRICS_UPDATE,
    SYSTEM_START,
    SYSTEM_STOP,
    AUTO_SCALE,
    FAULT_DETECTED,
    FAULT_RECOVERED,
    CUSTOM
};

struct Event {
    EventType type;
    std::string source;
    std::string message;
    std::chrono::system_clock::time_point timestamp;
    nlohmann::json data;
    
    nlohmann::json toJson() const {
        nlohmann::json j;
        j["type"] = static_cast<int>(type);
        j["type_name"] = typeToString(type);
        j["source"] = source;
        j["message"] = message;
        j["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
            timestamp.time_since_epoch()).count();
        j["data"] = data;
        return j;
    }
    
    static std::string typeToString(EventType type) {
        switch (type) {
            case EventType::NODE_JOIN: return "node_join";
            case EventType::NODE_LEAVE: return "node_leave";
            case EventType::NODE_HEALTH_CHANGE: return "node_health_change";
            case EventType::TASK_SUBMITTED: return "task_submitted";
            case EventType::TASK_STARTED: return "task_started";
            case EventType::TASK_COMPLETED: return "task_completed";
            case EventType::TASK_FAILED: return "task_failed";
            case EventType::TASK_CANCELLED: return "task_cancelled";
            case EventType::TASK_RETRY: return "task_retry";
            case EventType::METRICS_UPDATE: return "metrics_update";
            case EventType::SYSTEM_START: return "system_start";
            case EventType::SYSTEM_STOP: return "system_stop";
            case EventType::AUTO_SCALE: return "auto_scale";
            case EventType::FAULT_DETECTED: return "fault_detected";
            case EventType::FAULT_RECOVERED: return "fault_recovered";
            default: return "custom";
        }
    }
};

class EventBus {
public:
    EventBus() = default;
    ~EventBus() = default;
    
    bool initialize();
    void shutdown();
    
    void publish(const Event& event);
    void publish(EventType type, const std::string& source, const std::string& message);
    
    std::vector<Event> consume();
    std::vector<Event> consume(size_t maxCount);
    
    using CallbackId = size_t;
    CallbackId subscribe(std::function<void(const Event&)> callback);
    void unsubscribe(CallbackId id);
    
    size_t getQueueSize() const;
    void clear();
    
private:
    std::queue<Event> eventQueue_;
    std::unordered_map<CallbackId, std::function<void(const Event&)>> subscribers_;
    CallbackId nextId_{0};
    mutable std::mutex eventMutex_;
    std::condition_variable cv_;
    std::atomic<bool> running_{false};
    std::thread workerThread_;
    
    void workerLoop();
};

} 

#endif
