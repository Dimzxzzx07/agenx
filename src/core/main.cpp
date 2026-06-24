#include "engine.hpp"
#include "cli/cli.hpp"
#include <iostream>
#include <signal.h>
#include <cstdlib>

using namespace agenx;

static Engine& engine = Engine::getInstance();

void signalHandler(int signal) {
    std::cout << "\nShutting down..." << std::endl;
    engine.shutdown();
    exit(0);
}

int main(int argc, char** argv) {
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    
    if (argc > 1 && std::string(argv[1]) == "--server") {
        std::cerr << "Error: Server mode not supported in CLI binary. Use agenx-server instead." << std::endl;
        return 1;
    }
    
    CLI cli;
    return cli.run(argc, argv);
}
