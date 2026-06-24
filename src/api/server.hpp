#ifndef AGENX_API_SERVER_HPP
#define AGENX_API_SERVER_HPP

#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <httplib.h>

namespace agenx {

class ApiServer {
public:
    ApiServer() = default;
    ~ApiServer() = default;
    
    bool initialize(int port, int uiPort, bool enableWeb);
    void shutdown();
    
    bool isRunning() const;
    int getPort() const;
    
private:
    std::unique_ptr<httplib::Server> server_;
    std::thread serverThread_;
    std::atomic<bool> running_{false};
    int port_{8080};
    int uiPort_{3000};
    bool enableWeb_{false};
    
    void setupRoutes();
    void runServer();
    void spawnNodeJsDashboard();
};

}

#endif