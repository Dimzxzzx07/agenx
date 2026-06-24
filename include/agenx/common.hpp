#ifndef AGENX_COMMON_HPP
#define AGENX_COMMON_HPP

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <atomic>
#include <mutex>
#include <thread>
#include <chrono>
#include <functional>
#include <algorithm>
#include <random>
#include <sstream>
#include <iomanip>
#include <fstream>

namespace agenx {

using std::string;
using std::vector;
using std::map;
using std::unique_ptr;
using std::shared_ptr;
using std::atomic;
using std::mutex;
using std::lock_guard;
using std::unique_lock;

}

#endif