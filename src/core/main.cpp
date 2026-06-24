#include "engine.hpp"
#include "cli/cli.hpp"
#include "api/server.hpp"
#include <iostream>
#include <signal.h>
#include <cstdlib>

using namespace agenx;

static Engine& engine = Engine::getInstance();
static ApiServer* apiServer = nullptr;

void signalHandler(int signal) {
    std::cout << "\nShutting down..." << std::endl;
    if (apiServer) {
        apiServer->shutdown();
    }
    engine.shutdown();
    exit(0);
}

int main(int argc, char** argv) {
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    if (argc > 1 && std::string(argv[1]) == "--server") {
        int port = 8080;
        int uiPort = 3000;
        bool enableWeb = false;
        
        for (int i = 2; i < argc; i++) {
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
        
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
    
    CLI cli;
    return cli.run(argc, argv);
}