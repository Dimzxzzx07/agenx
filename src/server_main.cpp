#include "engine.hpp"
#include "api/server.hpp"
#include <iostream>
#include <signal.h>
#include <cstdlib>
#include <thread>
#include <chrono>

using namespace agenx;

static Engine& engine = Engine::getInstance();
static ApiServer* apiServer = nullptr;

void signalHandlerServer(int signal) {
    std::cout << "\nShutting down server..." << std::endl;
    if (apiServer) {
        apiServer->shutdown();
    }
    engine.shutdown();
    exit(0);
}

int main(int argc, char** argv) {
    signal(SIGINT, signalHandlerServer);
    signal(SIGTERM, signalHandlerServer);
    
    int port = 8080;
    int uiPort = 3000;
    bool enableWeb = false;
    
    for (int i = 1; i < argc; i++) {
        if (std::string(argv[i]) == "--port" && i + 1 < argc) {
            port = std::atoi(argv[++i]);
        } else if (std::string(argv[i]) == "--ui-port" && i + 1 < argc) {
            uiPort = std::atoi(argv[++i]);
        } else if (std::string(argv[i]) == "--enable-web") {
            enableWeb = true;
        }
    }
    
    if (!engine.initialize("config/cluster.yaml")) {
        std::cerr << "Failed to initialize engine" << std::endl;
        return 1;
    }
    
    ApiServer server;
    apiServer = &server;
    server.initialize(port, uiPort, enableWeb);
    
    std::cout << "AGENX Server running on port " << port << std::endl;
    if (enableWeb) {
        std::cout << "Web UI available on port " << uiPort << std::endl;
    }
    
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    return 0;
}
