#ifndef AGENX_TYPES_HPP
#define AGENX_TYPES_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace agenx {

using int8 = int8_t;
using int16 = int16_t;
using int32 = int32_t;
using int64 = int64_t;
using uint8 = uint8_t;
using uint16 = uint16_t;
using uint32 = uint32_t;
using uint64 = uint64_t;

using byte = uint8_t;
using bytes = std::vector<byte>;

struct Version {
    int major;
    int minor;
    int patch;
    std::string build;
    
    std::string toString() const {
        return std::to_string(major) + "." + std::to_string(minor) + "." + 
               std::to_string(patch) + (build.empty() ? "" : "-" + build);
    }
};

}

#endif