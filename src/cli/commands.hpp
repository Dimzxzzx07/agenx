#ifndef AGENX_CLI_COMMANDS_HPP
#define AGENX_CLI_COMMANDS_HPP

#include <string>
#include <vector>

namespace agenx {
namespace commands {

int cmdNode(const std::vector<std::string>& args);
int cmdJob(const std::vector<std::string>& args);
int cmdTop(const std::vector<std::string>& args);
int cmdInspect(const std::vector<std::string>& args);
int cmdEvent(const std::vector<std::string>& args);
int cmdConfig(const std::vector<std::string>& args);
int cmdCompletion(const std::vector<std::string>& args);
int cmdVersion(const std::vector<std::string>& args);
int cmdHelp(const std::vector<std::string>& args);

}
}

#endif