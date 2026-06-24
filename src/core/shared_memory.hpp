#ifndef AGENX_SHARED_MEMORY_HPP
#define AGENX_SHARED_MEMORY_HPP

#include <string>
#include <cstddef>
#include <unordered_map>
#include <mutex>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>

namespace agenx {

class SharedMemory {
public:
    SharedMemory() = default;
    ~SharedMemory() = default;
    
    bool initialize(const std::string& name, size_t size);
    void cleanup();
    
    bool write(const std::string& key, const void* data, size_t size);
    bool read(const std::string& key, void* data, size_t size);
    bool exists(const std::string& key) const;
    
    template<typename T>
    bool write(const std::string& key, const T& value) {
        return write(key, &value, sizeof(T));
    }
    
    template<typename T>
    bool read(const std::string& key, T& value) {
        return read(key, &value, sizeof(T));
    }
    
private:
    std::string shmName_;
    void* shmPtr_{nullptr};
    size_t shmSize_{0};
    int shmFd_{-1};
    std::unordered_map<std::string, size_t> offsets_;
    mutable std::mutex shmMutex_;
    size_t currentOffset_{0};
    
    struct Header {
        size_t totalSize;
        size_t usedSize;
        uint32_t magic;
    };
};

}

#endif