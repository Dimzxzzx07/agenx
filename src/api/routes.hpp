#ifndef AGENX_API_ROUTES_HPP
#define AGENX_API_ROUTES_HPP

#include <httplib.h>
#include <nlohmann/json.hpp>

namespace agenx {
namespace api {

void setupRoutes(httplib::Server& server);

}
}

#endif