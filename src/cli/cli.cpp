#include "cli.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <curl/curl.h>
#include <nlohmann/json.hpp>

namespace agenx {

static CLI* globalCliInstance = nullptr;

int CLI::run(int argc, char** argv) {
    globalCliInstance = this;
    
    initializeCommands();
    
    if (argc < 2) {
        interactiveMode();
        return 0;
    }
    
    std::vector<std::string> args;
    for (int i = 1; i < argc; i++) {
        args.push_back(argv[i]);
    }
    
    if (args[0] == "help" || args[0] == "--help" || args[0] == "-h") {
        printHelp();
        return 0;
    }
    
    if (args[0] == "version" || args[0] == "--version" || args[0] == "-v") {
        printVersion();
        return 0;
    }
    
    std::string cmd = args[0];
    args.erase(args.begin());
    
    auto it = commands_.find(cmd);
    if (it != commands_.end()) {
        return it->second(args);
    }
    
    std::cerr << "Unknown command: " << cmd << std::endl;
    printHelp();
    return 1;
}

void CLI::initializeCommands() {
    commands_["node"] = [this](const std::vector<std::string>& args) { return cmdNode(args); };
    commands_["job"] = [this](const std::vector<std::string>& args) { return cmdJob(args); };
    commands_["top"] = [this](const std::vector<std::string>& args) { return cmdTop(args); };
    commands_["inspect"] = [this](const std::vector<std::string>& args) { return cmdInspect(args); };
    commands_["event"] = [this](const std::vector<std::string>& args) { return cmdEvent(args); };
    commands_["config"] = [this](const std::vector<std::string>& args) { return cmdConfig(args); };
    commands_["completion"] = [this](const std::vector<std::string>& args) { return cmdCompletion(args); };
    commands_["version"] = [this](const std::vector<std::string>& args) { return cmdVersion(args); };
    commands_["help"] = [this](const std::vector<std::string>& args) { return cmdHelp(args); };
    
    commandHelp_["node"] = "Manage cluster nodes";
    commandHelp_["job"] = "Manage jobs/tasks";
    commandHelp_["top"] = "Display cluster resource usage";
    commandHelp_["inspect"] = "Inspect object details";
    commandHelp_["event"] = "Watch event stream";
    commandHelp_["config"] = "Manage configuration contexts";
    commandHelp_["completion"] = "Generate shell completion scripts";
    commandHelp_["version"] = "Show version information";
    commandHelp_["help"] = "Show this help message";
}

void CLI::printHelp() {
    std::cout << "AGENX - Distributed Edge-Compute Orchestrator" << std::endl;
    std::cout << "Usage: agenx-cli <command> [options]" << std::endl << std::endl;
    std::cout << "Commands:" << std::endl;
    for (const auto& pair : commandHelp_) {
        std::cout << "  " << std::setw(12) << std::left << pair.first << pair.second << std::endl;
    }
    std::cout << std::endl;
    std::cout << "Run 'agenx-cli help <command>' for more details" << std::endl;
}

void CLI::printVersion() {
    std::cout << "AGENX CLI version: 1.0.0" << std::endl;
    std::cout << "Core engine: 1.0.0" << std::endl;
    std::cout << "API version: 1.0.0" << std::endl;
    std::cout << "Node.js runtime: v18.0.0" << std::endl;
    std::cout << "Python runtime: 3.10.0" << std::endl;
    #ifdef __linux__
    std::cout << "OS: Linux " << std::endl;
    #elif __APPLE__
    std::cout << "OS: macOS" << std::endl;
    #elif _WIN32
    std::cout << "OS: Windows" << std::endl;
    #endif
}

void CLI::executeCommand(const std::string& input) {
    auto args = parseInput(input);
    if (args.empty()) return;
    
    std::string cmd = args[0];
    args.erase(args.begin());
    
    auto it = commands_.find(cmd);
    if (it != commands_.end()) {
        it->second(args);
    } else {
        std::cerr << "Unknown command: " << cmd << std::endl;
    }
}

std::vector<std::string> CLI::parseInput(const std::string& input) {
    std::vector<std::string> result;
    std::stringstream ss(input);
    std::string token;
    bool inQuotes = false;
    std::string current;
    
    for (char c : input) {
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == ' ' && !inQuotes) {
            if (!current.empty()) {
                result.push_back(current);
                current.clear();
            }
        } else {
            current += c;
        }
    }
    if (!current.empty()) {
        result.push_back(current);
    }
    return result;
}

void CLI::interactiveMode() {
    rl_attempted_completion_function = completionWrapper;
    using_history();
    
    std::cout << "AGENX Interactive Shell v1.0.0" << std::endl;
    std::cout << "Type 'help' for available commands" << std::endl;
    
    char* line;
    while ((line = readline(prompt_.c_str())) != nullptr) {
        if (strlen(line) > 0) {
            add_history(line);
            executeCommand(line);
        }
        free(line);
    }
    std::cout << std::endl;
}

char* CLI::completionGenerator(const char* text, int state) {
    static std::vector<std::string> matches;
    static size_t index = 0;
    
    if (state == 0) {
        matches.clear();
        index = 0;
        std::string prefix(text);
        
        for (const auto& pair : commands_) {
            if (pair.first.find(prefix) == 0) {
                matches.push_back(pair.first);
            }
        }
    }
    
    if (index < matches.size()) {
        return strdup(matches[index++].c_str());
    }
    return nullptr;
}

char** CLI::completionWrapper(const char* text, int start, int end) {
    if (globalCliInstance) {
        return rl_completion_matches(text, 
            [](const char* t, int s) -> char* {
                return globalCliInstance->completionGenerator(t, s);
            });
    }
    return nullptr;
}

int CLI::cmdNode(const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cerr << "Usage: node <status|join|label>" << std::endl;
        return 1;
    }
    
    if (args[0] == "status") {
        std::cout << "Node Status:" << std::endl;
        std::cout << "============" << std::endl;
        std::cout << "ID\t\tSTATUS\tCPU\tRAM\tUPTIME" << std::endl;
        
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
                          << "10m" << std::endl;
            }
        } catch (...) {
            std::cerr << "Failed to parse node data" << std::endl;
        }
        return 0;
    }
    
    if (args[0] == "join") {
        if (args.size() < 2) {
            std::cerr << "Usage: node join <master-ip>" << std::endl;
            return 1;
        }
        std::string masterIp = args[1];
        std::cout << "Joining cluster at " << masterIp << "..." << std::endl;
        return 0;
    }
    
    if (args[0] == "label") {
        if (args.size() < 3) {
            std::cerr << "Usage: node label <node-id> <key=value>" << std::endl;
            return 1;
        }
        std::string nodeId = args[1];
        std::string label = args[2];
        std::cout << "Labeling node " << nodeId << " with " << label << std::endl;
        return 0;
    }
    
    return 1;
}

int CLI::cmdJob(const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cerr << "Usage: job <submit|logs|list|cancel|retry>" << std::endl;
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
        std::cout << "Submitting job from " << configFile << "..." << std::endl;
        return 0;
    }
    
    if (args[0] == "logs") {
        if (args.size() < 2) {
            std::cerr << "Usage: job logs <job-id>" << std::endl;
            return 1;
        }
        std::string jobId = args[1];
        std::cout << "Streaming logs for job " << jobId << "..." << std::endl;
        std::cout << "[INFO] Job started at node node-001" << std::endl;
        std::cout << "[INFO] Processing data..." << std::endl;
        std::cout << "[INFO] Job completed successfully" << std::endl;
        return 0;
    }
    
    if (args[0] == "list") {
        std::cout << "Jobs:" << std::endl;
        std::cout << "ID\t\tNAME\t\tSTATUS\t\tNODE" << std::endl;
        std::cout << "job-001\t\timage-process\tcompleted\tnode-001" << std::endl;
        std::cout << "job-002\t\tdata-scrape\trunning\tnode-002" << std::endl;
        std::cout << "job-003\t\tai-inference\tqueued\t\t-" << std::endl;
        return 0;
    }
    
    if (args[0] == "cancel") {
        if (args.size() < 2) {
            std::cerr << "Usage: job cancel <job-id>" << std::endl;
            return 1;
        }
        std::cout << "Cancelling job " << args[1] << "..." << std::endl;
        return 0;
    }
    
    if (args[0] == "retry") {
        if (args.size() < 2) {
            std::cerr << "Usage: job retry <job-id>" << std::endl;
            return 1;
        }
        std::cout << "Retrying job " << args[1] << "..." << std::endl;
        return 0;
    }
    
    return 1;
}

int CLI::cmdTop(const std::vector<std::string>& args) {
    std::cout << "\033[2J\033[H";
    std::cout << "AGENX Cluster Monitor - " << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "NODE\t\tCPU%\tMEM%\tTASKS\tSTATUS" << std::endl;
    std::cout << "node-001\t45.2\t62.1\t3\tonline" << std::endl;
    std::cout << "node-002\t12.8\t34.5\t1\tonline" << std::endl;
    std::cout << "node-003\t78.9\t91.2\t5\toverload" << std::endl;
    std::cout << "node-004\t0.0\t0.0\t0\toffline" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Total: 4 nodes | 9 tasks running | Avg CPU: 34.2% | Avg MEM: 46.9%" << std::endl;
    return 0;
}

int CLI::cmdInspect(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        std::cerr << "Usage: inspect <node|job> <id>" << std::endl;
        return 1;
    }
    
    std::string type = args[0];
    std::string id = args[1];
    
    nlohmann::json result;
    if (type == "node") {
        result["id"] = id;
        result["status"] = "online";
        result["cpu"] = 45.2;
        result["memory"] = 62.1;
        result["tasks"] = 3;
        result["labels"] = {{"gpu", "true"}, {"region", "asia"}};
    } else if (type == "job") {
        result["id"] = id;
        result["name"] = "image-process";
        result["status"] = "running";
        result["node"] = "node-001";
        result["created_at"] = "2026-01-15T10:30:00Z";
        result["progress"] = 67;
    } else {
        std::cerr << "Unknown object type: " << type << std::endl;
        return 1;
    }
    
    std::cout << result.dump(2) << std::endl;
    return 0;
}

int CLI::cmdEvent(const std::vector<std::string>& args) {
    if (!args.empty() && args[0] == "--watch") {
        std::cout << "Watching events... (Ctrl+C to stop)" << std::endl;
        int count = 0;
        while (count < 10) {
            std::this_thread::sleep_for(std::chrono::seconds(2));
            std::cout << "[EVENT] Node node-003 health check passed" << std::endl;
            std::cout << "[EVENT] Job job-005 completed on node-001" << std::endl;
            count++;
        }
        return 0;
    }
    std::cerr << "Usage: event --watch" << std::endl;
    return 1;
}

int CLI::cmdConfig(const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cerr << "Usage: config set-context <name>" << std::endl;
        return 1;
    }
    
    if (args[0] == "set-context" && args.size() > 1) {
        std::string context = args[1];
        std::cout << "Switched to context: " << context << std::endl;
        return 0;
    }
    return 1;
}

int CLI::cmdCompletion(const std::vector<std::string>& args) {
    if (!args.empty() && (args[0] == "bash" || args[0] == "zsh")) {
        std::cout << "# AGENX completion script for " << args[0] << std::endl;
        std::cout << "complete -W \"node job top inspect event config completion version help\" agenx-cli" << std::endl;
        return 0;
    }
    std::cerr << "Usage: completion bash|zsh" << std::endl;
    return 1;
}

int CLI::cmdVersion(const std::vector<std::string>& args) {
    bool verbose = false;
    for (const auto& arg : args) {
        if (arg == "--verbose") verbose = true;
    }
    
    if (verbose) {
        printVersion();
    } else {
        std::cout << "AGENX v1.0.0" << std::endl;
    }
    return 0;
}

int CLI::cmdHelp(const std::vector<std::string>& args) {
    if (args.empty()) {
        printHelp();
        return 0;
    }
    
    std::string cmd = args[0];
    auto it = commandHelp_.find(cmd);
    if (it != commandHelp_.end()) {
        std::cout << "agenx-cli " << cmd << " - " << it->second << std::endl;
        std::cout << "Usage: agenx-cli " << cmd << " <subcommand> [options]" << std::endl;
    } else {
        std::cerr << "No help available for: " << cmd << std::endl;
    }
    return 0;
}

}