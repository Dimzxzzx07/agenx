#include "websocket.hpp"
#include <nlohmann/json.hpp>
#include <iostream>

namespace agenx {

bool WebSocketServer::initialize(int port) {
    port_ = port;
    running_ = true;
    
    try {
        server_.init_asio();
        server_.set_message_handler(std::bind(&WebSocketServer::onMessage, this, 
            std::placeholders::_1, std::placeholders::_2));
        server_.set_open_handler(std::bind(&WebSocketServer::onOpen, this, 
            std::placeholders::_1));
        server_.set_close_handler(std::bind(&WebSocketServer::onClose, this, 
            std::placeholders::_1));
        
        server_.listen(port_);
        server_.start_accept();
        
        serverThread_ = std::thread(&WebSocketServer::runServer, this);
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "WebSocket server failed: " << e.what() << std::endl;
        return false;
    }
}

void WebSocketServer::shutdown() {
    running_ = false;
    server_.stop();
    if (serverThread_.joinable()) {
        serverThread_.join();
    }
}

void WebSocketServer::runServer() {
    server_.run();
}

void WebSocketServer::broadcast(const std::string& message) {
    std::lock_guard<std::mutex> lock(connectionMutex_);
    
    for (const auto& hdl : connections_) {
        try {
            server_.send(hdl, message, websocketpp::frame::opcode::text);
        } catch (const std::exception& e) {
            std::cerr << "Failed to send message: " << e.what() << std::endl;
        }
    }
}

void WebSocketServer::broadcast(const nlohmann::json& message) {
    broadcast(message.dump());
}

void WebSocketServer::setOnMessage(std::function<void(const std::string&)> callback) {
    onMessageCallback_ = callback;
}

void WebSocketServer::setOnConnect(std::function<void(const std::string&)> callback) {
    onConnectCallback_ = callback;
}

void WebSocketServer::setOnDisconnect(std::function<void(const std::string&)> callback) {
    onDisconnectCallback_ = callback;
}

bool WebSocketServer::isRunning() const {
    return running_.load();
}

int WebSocketServer::getPort() const {
    return port_;
}

size_t WebSocketServer::getConnectionCount() const {
    std::lock_guard<std::mutex> lock(connectionMutex_);
    return connections_.size();
}

void WebSocketServer::onMessage(websocketpp::connection_hdl hdl, WebSocketServerType::message_ptr msg) {
    if (onMessageCallback_) {
        onMessageCallback_(msg->get_payload());
    }
}

void WebSocketServer::onOpen(websocketpp::connection_hdl hdl) {
    std::lock_guard<std::mutex> lock(connectionMutex_);
    connections_.insert(hdl);
    
    if (onConnectCallback_) {
        onConnectCallback_(getConnectionId(hdl));
    }
}

void WebSocketServer::onClose(websocketpp::connection_hdl hdl) {
    std::lock_guard<std::mutex> lock(connectionMutex_);
    connections_.erase(hdl);
    
    if (onDisconnectCallback_) {
        onDisconnectCallback_(getConnectionId(hdl));
    }
}

std::string WebSocketServer::getConnectionId(websocketpp::connection_hdl hdl) {
    auto con = server_.get_con_from_hdl(hdl);
    return std::to_string(reinterpret_cast<uintptr_t>(con.get()));
}

}