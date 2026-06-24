#include "scheduler.hpp"
#include <algorithm>
#include <chrono>
#include <random>
#include <iostream>

namespace agenx {

bool Scheduler::initialize(ClusterManager* cluster, SharedMemory* shm) {
    cluster_ = cluster;
    shm_ = shm;
    running_ = true;
    
    dispatchThread_ = std::thread(&Scheduler::dispatchLoop, this);
    monitorThread_ = std::thread(&Scheduler::monitorLoop, this);
    
    return true;
}

void Scheduler::shutdown() {
    running_ = false;
    cv_.notify_all();
    if (dispatchThread_.joinable()) dispatchThread_.join();
    if (monitorThread_.joinable()) monitorThread_.join();
}

bool Scheduler::submitTask(const Task& task) {
    std::lock_guard<std::mutex> lock(schedulerMutex_);
    
    Task newTask = task;
    newTask.id = task.id.empty() ? "task_" + std::to_string(tasks_.size() + 1) : task.id;
    newTask.status = TaskStatus::PENDING;
    newTask.createdAt = std::chrono::system_clock::now();
    newTask.retryCount = 0;
    newTask.maxRetries = task.maxRetries > 0 ? task.maxRetries : 3;
    
    tasks_[newTask.id] = newTask;
    pendingQueue_.push(newTask.id);
    cv_.notify_one();
    
    shm_->write(("task_" + newTask.id).c_str(), &newTask, sizeof(newTask));
    
    return true;
}

bool Scheduler::cancelTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(schedulerMutex_);
    
    auto it = tasks_.find(taskId);
    if (it == tasks_.end()) return false;
    
    if (it->second.status == TaskStatus::RUNNING) {
        cluster_->killTask(taskId, it->second.assignedNode);
    }
    
    it->second.status = TaskStatus::CANCELLED;
    it->second.completedAt = std::chrono::system_clock::now();
    
    return true;
}

bool Scheduler::retryTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(schedulerMutex_);
    
    auto it = tasks_.find(taskId);
    if (it == tasks_.end()) return false;
    
    if (it->second.status != TaskStatus::FAILED && it->second.status != TaskStatus::CANCELLED) {
        return false;
    }
    
    it->second.status = TaskStatus::RETRYING;
    it->second.retryCount++;
    retryQueue_.push(taskId);
    cv_.notify_one();
    
    return true;
}

std::vector<Task> Scheduler::getTasks(TaskStatus status) {
    std::lock_guard<std::mutex> lock(schedulerMutex_);
    
    std::vector<Task> result;
    for (const auto& pair : tasks_) {
        if (status == TaskStatus::ALL || pair.second.status == status) {
            result.push_back(pair.second);
        }
    }
    return result;
}

Task Scheduler::getTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(schedulerMutex_);
    
    auto it = tasks_.find(taskId);
    if (it != tasks_.end()) {
        return it->second;
    }
    return Task{};
}

void Scheduler::setStrategy(const std::string& strategy) {
    std::lock_guard<std::mutex> lock(schedulerMutex_);
    strategy_ = strategy;
}

void Scheduler::dispatchLoop() {
    while (running_) {
        std::unique_lock<std::mutex> lock(schedulerMutex_);
        cv_.wait(lock, [this]() {
            return !pendingQueue_.empty() || !retryQueue_.empty() || !running_;
        });
        
        if (!running_) break;
        
        std::string taskId;
        if (!retryQueue_.empty()) {
            taskId = retryQueue_.front();
            retryQueue_.pop();
        } else if (!pendingQueue_.empty()) {
            taskId = pendingQueue_.front();
            pendingQueue_.pop();
        }
        
        lock.unlock();
        
        if (!taskId.empty()) {
            assignTask(taskId);
        }
    }
}

void Scheduler::assignTask(const std::string& taskId) {
    std::lock_guard<std::mutex> lock(schedulerMutex_);
    
    auto it = tasks_.find(taskId);
    if (it == tasks_.end()) return;
    
    Task& task = it->second;
    
    for (const auto& depId : task.dependencies) {
        auto depIt = tasks_.find(depId);
        if (depIt == tasks_.end() || 
            (depIt->second.status != TaskStatus::COMPLETED)) {
            pendingQueue_.push(taskId);
            return;
        }
    }
    
    std::string nodeId = selectNode(task);
    if (nodeId.empty()) {
        pendingQueue_.push(taskId);
        return;
    }
    
    task.status = TaskStatus::RUNNING;
    task.assignedNode = nodeId;
    task.startedAt = std::chrono::system_clock::now();
    
    if (!executeTask(task, nodeId)) {
        task.status = TaskStatus::FAILED;
        task.errorMessage = "Failed to execute task on node " + nodeId;
        task.completedAt = std::chrono::system_clock::now();
        
        if (task.retryCount < task.maxRetries) {
            retryQueue_.push(taskId);
        }
    }
    
    shm_->write(("task_" + taskId).c_str(), &task, sizeof(task));
}

void Scheduler::monitorLoop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(5));
        
        std::lock_guard<std::mutex> lock(schedulerMutex_);
        for (auto& pair : tasks_) {
            Task& task = pair.second;
            if (task.status == TaskStatus::RUNNING) {
                auto now = std::chrono::system_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::seconds>(
                    now - task.startedAt).count();
                if (duration > 3600) {
                    task.status = TaskStatus::FAILED;
                    task.errorMessage = "Task timeout exceeded 1 hour";
                    task.completedAt = now;
                    
                    if (task.retryCount < task.maxRetries) {
                        retryQueue_.push(task.id);
                    }
                }
            }
        }
    }
}

std::string Scheduler::selectNode(const Task& task) {
    if (strategy_ == "round_robin") {
        loadBalancerRoundRobin(task);
    } else if (strategy_ == "least_loaded") {
        loadBalancerLeastLoaded(task);
    } else if (strategy_ == "label_aware") {
        loadBalancerLabelAware(task);
    } else {
        loadBalancerRoundRobin(task);
    }
    
    auto workers = cluster_->getWorkers();
    for (const auto& worker : workers) {
        if (worker.status == WorkerStatus::ONLINE && worker.currentTasks < worker.maxTasks) {
            bool match = true;
            for (const auto& label : task.labels) {
                auto it = worker.labels.find(label.first);
                if (it == worker.labels.end() || it->second != label.second) {
                    match = false;
                    break;
                }
            }
            if (match) {
                return worker.id;
            }
        }
    }
    return "";
}

bool Scheduler::executeTask(const Task& task, const std::string& nodeId) {
    return cluster_->executeTaskOnNode(task, nodeId);
}

void Scheduler::loadBalancerRoundRobin(const Task& task) {
    static size_t index = 0;
    auto workers = cluster_->getWorkers();
    if (workers.empty()) return;
    index = (index + 1) % workers.size();
}

void Scheduler::loadBalancerLeastLoaded(const Task& task) {
    auto workers = cluster_->getWorkers();
    if (workers.empty()) return;
    
    auto it = std::min_element(workers.begin(), workers.end(),
        [](const Worker& a, const Worker& b) {
            return a.currentTasks < b.currentTasks;
        });
}

void Scheduler::loadBalancerLabelAware(const Task& task) {
    auto workers = cluster_->getWorkers();
    if (workers.empty()) return;
    
    std::vector<Worker> candidates;
    for (const auto& worker : workers) {
        bool match = true;
        for (const auto& label : task.labels) {
            auto it = worker.labels.find(label.first);
            if (it == worker.labels.end() || it->second != label.second) {
                match = false;
                break;
            }
        }
        if (match) {
            candidates.push_back(worker);
        }
    }
    
    if (candidates.empty()) {
        loadBalancerRoundRobin(task);
    }
}

}