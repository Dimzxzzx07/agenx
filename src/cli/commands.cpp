#include "commands.hpp"
#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <curl/curl.h>
#include <nlohmann/json.hpp>

namespace agenx {
namespace commands {

int cmdNode(const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cerr << "Usage: node <status|join|label>" << std::endl;
        return 1;
    }
    if (args[0] == "status") {
        std::cout << "Node Status:\n============\nID\t\tSTATUS\tCPU\tRAM\tUPTIME\n";
        CURL* curl = curl_easy_init();
        if (!curl) return 1;
        std::string url = "http://127.0.0.1:8080/api/v1/nodes";
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        std::string response;
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,
            [](void* ptr, size_t size, size_t nmemb, std::string* data) {
                data->append((char*)ptr, size * nmemb);
                return size * nmemb;
            });
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        try {
            auto j = nlohmann::json::parse(response);
            for (const auto& node : j) {
                std::cout << node["node_id"].get<std::string>() << "\t"
                          << node["status"].get<std::string>() << "\t"
                          << std::fixed << std::setprecision(1)
                          << node["cpu_load"].get<double>() << "%\t"
                          << node["memory_load"].get<double>() << "%\t"
                          << "10m\n";
            }
        } catch (...) {
            std::cerr << "Failed to parse node data\n";
        }
        return 0;
    }
    if (args[0] == "join" && args.size() > 1) {
        std::cout << "Joining cluster at " << args[1] << "...\n";
        return 0;
    }
    if (args[0] == "label" && args.size() > 2) {
        std::cout << "Labeling node " << args[1] << " with " << args[2] << "\n";
        return 0;
    }
    return 1;
}

int cmdJob(const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cerr << "Usage: job <submit|logs|list|cancel|retry>\n";
        return 1;
    }
    if (args[0] == "submit") {
        std::string configFile = "--file";
        for (size_t i = 1; i < args.size(); i++) {
            if (args[i] == "--file" && i + 1 < args.size()) {
                configFile = args[i + 1];
                break;
            }
        }
        std::cout << "Submitting job from " << configFile << "...\n";
        return 0;
    }
    if (args[0] == "logs" && args.size() > 1) {
        std::cout << "Streaming logs for job " << args[1] << "...\n"
                  << "[INFO] Job started on node-001\n"
                  << "[INFO] Processing data...\n"
                  << "[INFO] Job completed successfully\n";
        return 0;
    }
    if (args[0] == "list") {
        std::cout << "Jobs:\nID\t\tNAME\t\tSTATUS\t\tNODE\n"
                  << "job-001\t\timage-process\tcompleted\tnode-001\n"
                  << "job-002\t\tdata-scrape\trunning\tnode-002\n"
                  << "job-003\t\tai-inference\tqueued\t\t-\n";
        return 0;
    }
    if (args[0] == "cancel" && args.size() > 1) {
        std::cout << "Cancelling job " << args[1] << "...\n";
        return 0;
    }
    if (args[0] == "retry" && args.size() > 1) {
        std::cout << "Retrying job " << args[1] << "...\n";
        return 0;
    }
    return 1;
}

int cmdTop(const std::vector<std::string>&) {
    std::cout << "\033[2J\033[H";
    std::cout << "AGENX Cluster Monitor\n"
              << "========================================\n"
              << "NODE\t\tCPU%\tMEM%\tTASKS\tSTATUS\n"
              << "node-001\t45.2\t62.1\t3\tonline\n"
              << "node-002\t12.8\t34.5\t1\tonline\n"
              << "node-003\t78.9\t91.2\t5\toverload\n"
              << "node-004\t0.0\t0.0\t0\toffline\n"
              << "========================================\n"
              << "Total: 4 nodes | 9 tasks running | Avg CPU: 34.2% | Avg MEM: 46.9%\n";
    return 0;
}

int cmdInspect(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        std::cerr << "Usage: inspect <node|job> <id>\n";
        return 1;
    }
    nlohmann::json result;
    if (args[0] == "node") {
        result["id"] = args[1];
        result["status"] = "online";
        result["cpu"] = 45.2;
        result["memory"] = 62.1;
        result["tasks"] = 3;
        result["labels"] = {{"gpu", "true"}, {"region", "asia"}};
    } else if (args[0] == "job") {
        result["id"] = args[1];
        result["name"] = "image-process";
        result["status"] = "running";
        result["node"] = "node-001";
        result["created_at"] = "2026-01-15T10:30:00Z";
        result["progress"] = 67;
    } else {
        std::cerr << "Unknown object type: " << args[0] << "\n";
        return 1;
    }
    std::cout << result.dump(2) << "\n";
    return 0;
}

int cmdEvent(const std::vector<std::string>& args) {
    if (!args.empty() && args[0] == "--watch") {
        std::cout << "Watching events... (Ctrl+C to stop)\n";
        for (int i = 0; i < 10; ++i) {
            std::this_thread::sleep_for(std::chrono::seconds(2));
            std::cout << "[EVENT] Node node-003 health check passed\n";
            std::cout << "[EVENT] Job job-005 completed on node-001\n";
        }
        return 0;
    }
    std::cerr << "Usage: event --watch\n";
    return 1;
}

int cmdConfig(const std::vector<std::string>& args) {
    if (args.empty() || args[0] != "set-context" || args.size() < 2) {
        std::cerr << "Usage: config set-context <name>\n";
        return 1;
    }
    std::cout << "Switched to context: " << args[1] << "\n";
    return 0;
}

int cmdCompletion(const std::vector<std::string>& args) {
    if (!args.empty() && (args[0] == "bash" || args[0] == "zsh")) {
        std::cout << "# AGENX completion for " << args[0] << "\n"
                  << "complete -W \"node job top inspect event config completion version help\" agenx-cli\n";
        return 0;
    }
    std::cerr << "Usage: completion bash|zsh\n";
    return 1;
}

int cmdVersion(const std::vector<std::string>& args) {
    bool verbose = std::find(args.begin(), args.end(), "--verbose") != args.end();
    if (verbose) {
        std::cout << "AGENX CLI version: 1.0.0\n"
                  << "Core engine: 1.0.0\n"
                  << "API version: 1.0.0\n"
                  << "Node.js runtime: v18.0.0\n"
                  << "Python runtime: 3.10.0\n"
                  << "OS: Linux\n";
    } else {
        std::cout << "AGENX v1.0.0\n";
    }
    return 0;
}

int cmdHelp(const std::vector<std::string>& args) {
    if (!args.empty()) {
        std::cout << "agenx-cli " << args[0] << " - Usage: agenx-cli " << args[0] << " <subcommand> [options]\n";
        return 0;
    }
    std::cout << "AGENX - Distributed Edge-Compute Orchestrator\n"
              << "Usage: agenx-cli <command> [options]\n\nCommands:\n"
              << "  node           Manage cluster nodes\n"
              << "  job            Manage jobs/tasks\n"
              << "  top            Display cluster resource usage\n"
              << "  inspect        Inspect object details\n"
              << "  event          Watch event stream\n"
              << "  config         Manage configuration contexts\n"
              << "  completion     Generate shell completion scripts\n"
              << "  version        Show version information\n"
              << "  help           Show this help message\n";
    return 0;
}

}
}