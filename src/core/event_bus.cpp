#include "event_bus.hpp"
#include <iostream>

namespace agenx {

bool EventBus::initialize() {
    running_ = true;
    workerThread_ = std::thread(&EventBus::workerLoop, this);
    return true;
}

void EventBus::shutdown() {
    running_ = false;
    cv_.notify_all();
    if (workerThread_.joinable()) {
        workerThread_.join();
    }
}

void EventBus::publish(const Event& event) {
    std::lock_guard<std::mutex> lock(eventMutex_);
    eventQueue_.push(event);
    cv_.notify_one();
}

void EventBus::publish(EventType type, const std::string& source, const std::string& message) {
    Event event;
    event.type = type;
    event.source = source;
    event.message = message;
    event.timestamp = std::chrono::system_clock::now();
    publish(event);
}

std::vector<Event> EventBus::consume() {
    return consume(std::numeric_limits<size_t>::max());
}

std::vector<Event> EventBus::consume(size_t maxCount) {
    std::lock_guard<std::mutex> lock(eventMutex_);
    
    std::vector<Event> result;
    size_t count = 0;
    while (!eventQueue_.empty() && count < maxCount) {
        result.push_back(eventQueue_.front());
        eventQueue_.pop();
        count++;
    }
    return result;
}

void EventBus::subscribe(std::function<void(const Event&)> callback) {
    std::lock_guard<std::mutex> lock(eventMutex_);
    subscribers_.push_back(callback);
}

void EventBus::unsubscribe(std::function<void(const Event&)> callback) {
    std::lock_guard<std::mutex> lock(eventMutex_);
    auto it = std::find(subscribers_.begin(), subscribers_.end(), callback);
    if (it != subscribers_.end()) {
        subscribers_.erase(it);
    }
}

size_t EventBus::getQueueSize() const {
    std::lock_guard<std::mutex> lock(eventMutex_);
    return eventQueue_.size();
}

void EventBus::clear() {
    std::lock_guard<std::mutex> lock(eventMutex_);
    while (!eventQueue_.empty()) {
        eventQueue_.pop();
    }
}

void EventBus::workerLoop() {
    while (running_) {
        std::unique_lock<std::mutex> lock(eventMutex_);
        cv_.wait(lock, [this]() {
            return !eventQueue_.empty() || !running_;
        });
        
        if (!running_) break;
        
        if (!eventQueue_.empty()) {
            Event event = eventQueue_.front();
            eventQueue_.pop();
            lock.unlock();
            
            for (const auto& callback : subscribers_) {
                try {
                    callback(event);
                } catch (const std::exception& e) {
                    std::cerr << "Event callback error: " << e.what() << std::endl;
                }
            }
            lock.lock();
        }
    }
}

}