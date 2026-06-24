#ifndef AGENX_WEBSOCKET_HPP
#define AGENX_WEBSOCKET_HPP

#include <string>
#include <vector>
#include <functional>
#include <thread>
#include <mutex>
#include <set>
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>
#include <nlohmann/json.hpp>

namespace agenx {

using WebSocketServerType = websocketpp::server<websocketpp::config::asio>;

class WebSocketServer {
public:
    WebSocketServer() = default;
    ~WebSocketServer() = default;
    
    bool initialize(int port);
    void shutdown();
    
    void broadcast(const std::string& message);
    void broadcast(const nlohmann::json& message);
    
    void setOnMessage(std::function<void(const std::string&)> callback);
    void setOnConnect(std::function<void(const std::string&)> callback);
    void setOnDisconnect(std::function<void(const std::string&)> callback);
    
    bool isRunning() const;
    int getPort() const;
    size_t getConnectionCount();
    
private:
    WebSocketServerType server_;
    std::set<websocketpp::connection_hdl, std::owner_less<websocketpp::connection_hdl>> connections_;
    mutable std::mutex connectionMutex_;
    std::thread serverThread_;
    std::atomic<bool> running_{false};
    int port_{8081};
    
    std::function<void(const std::string&)> onMessageCallback_;
    std::function<void(const std::string&)> onConnectCallback_;
    std::function<void(const std::string&)> onDisconnectCallback_;
    
    void runServer();
    void onMessage(websocketpp::connection_hdl hdl, WebSocketServerType::message_ptr msg);
    void onOpen(websocketpp::connection_hdl hdl);
    void onClose(websocketpp::connection_hdl hdl);
    
    std::string getConnectionId(websocketpp::connection_hdl hdl);
};

} 

#endif
