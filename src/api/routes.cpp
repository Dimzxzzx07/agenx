#include "routes.hpp"
#include <iostream>
#include <chrono>
#include <thread>

namespace agenx {
namespace api {

void setupRoutes(httplib::Server& server) {
    server.Get("/api/v1/health", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j{{"status", "ok"}, {"version", "1.0.0"}};
        res.set_content(j.dump(), "application/json");
    });

    server.Get("/api/v1/nodes", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j = nlohmann::json::array();
        j.push_back({{"node_id", "node-001"}, {"hostname", "worker1.local"}, {"status", "online"}, {"cpu_load", 45.2}, {"memory_load", 62.1}, {"uptime", 3600}});
        j.push_back({{"node_id", "node-002"}, {"hostname", "worker2.local"}, {"status", "online"}, {"cpu_load", 12.8}, {"memory_load", 34.5}, {"uptime", 7200}});
        j.push_back({{"node_id", "node-003"}, {"hostname", "worker3.local"}, {"status", "degraded"}, {"cpu_load", 78.9}, {"memory_load", 91.2}, {"uptime", 1800}});
        res.set_content(j.dump(), "application/json");
    });

    server.Post("/api/v1/nodes/join", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j{{"status", "ok"}, {"message", "Node joined successfully"}};
        res.set_content(j.dump(), "application/json");
    });

    server.Get("/api/v1/jobs", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j = nlohmann::json::array();
        j.push_back({{"id", "job-001"}, {"name", "image-process"}, {"status", "running"}, {"node", "node-001"}, {"created_at", "2026-01-15T10:30:00Z"}});
        res.set_content(j.dump(), "application/json");
    });

    server.Post("/api/v1/jobs", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j{{"id", "job-005"}, {"status", "submitted"}};
        res.set_content(j.dump(), "application/json");
    });

    server.Get(R"(/api/v1/jobs/(\d+)/logs)", [](const httplib::Request& req, httplib::Response& res) {
        std::string jobId = req.matches[1];
        nlohmann::json j{{"job_id", jobId}, {"logs", {"[INFO] Job started", "[INFO] Processing", "[INFO] Completed"}}};
        res.set_content(j.dump(), "application/json");
    });

    server.Delete(R"(/api/v1/jobs/(\d+))", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j{{"status", "cancelled"}};
        res.set_content(j.dump(), "application/json");
    });

    server.Post(R"(/api/v1/jobs/(\d+)/retry)", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j{{"status", "retrying"}};
        res.set_content(j.dump(), "application/json");
    });

    server.Get("/api/v1/metrics", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j{{"total_cpu", 34.2}, {"total_memory", 46.9}, {"tasks_running", 9}, {"tasks_queued", 3}, {"throughput", 12.5}};
        res.set_content(j.dump(), "application/json");
    });

    server.Get("/api/v1/events", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j = nlohmann::json::array();
        j.push_back({{"type", "node_join"}, {"source", "node-004"}, {"message", "Node joined cluster"}});
        res.set_content(j.dump(), "application/json");
    });
}

}
}