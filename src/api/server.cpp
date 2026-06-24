#include "server.hpp"
#include <iostream>
#include <cstdlib>
#include <nlohmann/json.hpp>

namespace agenx {

bool ApiServer::initialize(int port, int uiPort, bool enableWeb) {
    port_ = port;
    uiPort_ = uiPort;
    enableWeb_ = enableWeb;
    running_ = true;
    
    server_ = std::make_unique<httplib::Server>();
    setupRoutes();
    
    if (enableWeb_) {
        spawnNodeJsDashboard();
    }
    
    serverThread_ = std::thread(&ApiServer::runServer, this);
    
    return true;
}

void ApiServer::shutdown() {
    running_ = false;
    if (server_) {
        server_->stop();
    }
    if (serverThread_.joinable()) {
        serverThread_.join();
    }
}

void ApiServer::runServer() {
    std::cout << "API Server listening on port " << port_ << std::endl;
    if (enableWeb_) {
        std::cout << "Web UI available on http://localhost:" << uiPort_ << std::endl;
    }
    server_->listen("0.0.0.0", port_);
}

bool ApiServer::isRunning() const {
    return running_.load();
}

int ApiServer::getPort() const {
    return port_;
}

void ApiServer::setupRoutes() {
    server_->Get("/api/v1/health", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j;
        j["status"] = "ok";
        j["version"] = "1.0.0";
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Get("/api/v1/nodes", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j = nlohmann::json::array();
        nlohmann::json node;
        node["node_id"] = "node-001";
        node["hostname"] = "worker1.local";
        node["status"] = "online";
        node["cpu_load"] = 45.2;
        node["memory_load"] = 62.1;
        node["uptime"] = 3600;
        j.push_back(node);
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Post("/api/v1/nodes/join", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j;
        j["status"] = "ok";
        j["message"] = "Node joined successfully";
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Get("/api/v1/jobs", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j = nlohmann::json::array();
        nlohmann::json job;
        job["id"] = "job-001";
        job["name"] = "image-process";
        job["status"] = "running";
        job["node"] = "node-001";
        job["created_at"] = "2026-01-15T10:30:00Z";
        j.push_back(job);
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Post("/api/v1/jobs", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j;
        j["id"] = "job-005";
        j["status"] = "submitted";
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Get("/api/v1/jobs/:id/logs", [](const httplib::Request& req, httplib::Response& res) {
        std::string jobId = req.path_params.at("id");
        nlohmann::json j;
        j["job_id"] = jobId;
        j["logs"] = {"[INFO] Job started", "[INFO] Processing", "[INFO] Completed"};
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Delete("/api/v1/jobs/:id", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j;
        j["status"] = "cancelled";
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Post("/api/v1/jobs/:id/retry", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j;
        j["status"] = "retrying";
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Get("/api/v1/metrics", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j;
        j["total_cpu"] = 34.2;
        j["total_memory"] = 46.9;
        j["tasks_running"] = 9;
        j["tasks_queued"] = 3;
        j["throughput"] = 12.5;
        res.set_content(j.dump(), "application/json");
    });
    
    server_->Get("/api/v1/events", [](const httplib::Request& req, httplib::Response& res) {
        nlohmann::json j = nlohmann::json::array();
        nlohmann::json event;
        event["type"] = "node_join";
        event["source"] = "node-004";
        event["message"] = "Node joined cluster";
        j.push_back(event);
        res.set_content(j.dump(), "application/json");
    });
}

void ApiServer::spawnNodeJsDashboard() {
    std::string cmd = "cd nodejs && npm start -- --port " + std::to_string(uiPort_);
    std::thread([cmd]() {
        std::system(cmd.c_str());
    }).detach();
}

}