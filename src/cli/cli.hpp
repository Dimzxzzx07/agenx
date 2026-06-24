#ifndef AGENX_CLI_HPP
#define AGENX_CLI_HPP

#include <string>
#include <vector>
#include <map>
#include <functional>
#include <iostream>
#include <readline/readline.h>
#include <readline/history.h>

namespace agenx {

class CLI {
public:
    CLI() = default;
    ~CLI() = default;
    
    int run(int argc, char** argv);
    
private:
    std::map<std::string, std::function<int(const std::vector<std::string>&)>> commands_;
    std::map<std::string, std::string> commandHelp_;
    std::map<std::string, std::function<void()>> completionHandlers_;
    
    bool interactive_{false};
    std::string prompt_ = "agenx> ";
    
    void initializeCommands();
    void printHelp();
    void printVersion();
    void executeCommand(const std::string& input);
    std::vector<std::string> parseInput(const std::string& input);
    
    int cmdNode(const std::vector<std::string>& args);
    int cmdJob(const std::vector<std::string>& args);
    int cmdTop(const std::vector<std::string>& args);
    int cmdInspect(const std::vector<std::string>& args);
    int cmdEvent(const std::vector<std::string>& args);
    int cmdConfig(const std::vector<std::string>& args);
    int cmdCompletion(const std::vector<std::string>& args);
    int cmdVersion(const std::vector<std::string>& args);
    int cmdHelp(const std::vector<std::string>& args);
    
    void interactiveMode();
    char* completionGenerator(const char* text, int state);
    static char** completionWrapper(const char* text, int start, int end);
};

}

#endif