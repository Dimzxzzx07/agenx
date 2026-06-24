#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include "shared_memory.hpp"
#include <cstring>
#include <iostream>

namespace agenx {

bool SharedMemory::initialize(const std::string& name, size_t size) {
    std::lock_guard<std::mutex> lock(shmMutex_);
    
    shmName_ = name;
    shmSize_ = size + sizeof(Header);
    
    shmFd_ = shm_open(shmName_.c_str(), O_CREAT | O_RDWR, 0666);
    if (shmFd_ == -1) {
        std::cerr << "Failed to create shared memory: " << shmName_ << std::endl;
        return false;
    }
    
    if (ftruncate(shmFd_, shmSize_) == -1) {
        std::cerr << "Failed to set shared memory size" << std::endl;
        return false;
    }
    
    shmPtr_ = mmap(NULL, shmSize_, PROT_READ | PROT_WRITE, MAP_SHARED, shmFd_, 0);
    if (shmPtr_ == MAP_FAILED) {
        std::cerr << "Failed to map shared memory" << std::endl;
        return false;
    }
    
    Header* header = static_cast<Header*>(shmPtr_);
    if (header->magic != 0xDEADBEEF) {
        header->totalSize = shmSize_;
        header->usedSize = sizeof(Header);
        header->magic = 0xDEADBEEF;
        currentOffset_ = sizeof(Header);
    } else {
        currentOffset_ = header->usedSize;
    }
    
    return true;
}

void SharedMemory::cleanup() {
    std::lock_guard<std::mutex> lock(shmMutex_);
    
    if (shmPtr_ != nullptr && shmPtr_ != MAP_FAILED) {
        munmap(shmPtr_, shmSize_);
        shmPtr_ = nullptr;
    }
    
    if (shmFd_ != -1) {
        close(shmFd_);
        shmFd_ = -1;
    }
    
    shm_unlink(shmName_.c_str());
}

bool SharedMemory::write(const std::string& key, const void* data, size_t size) {
    std::lock_guard<std::mutex> lock(shmMutex_);
    
    if (currentOffset_ + size + sizeof(size_t) > shmSize_) {
        std::cerr << "Not enough shared memory space" << std::endl;
        return false;
    }
    
    size_t* sizePtr = reinterpret_cast<size_t*>(static_cast<char*>(shmPtr_) + currentOffset_);
    *sizePtr = size;
    currentOffset_ += sizeof(size_t);
    
    void* dest = static_cast<char*>(shmPtr_) + currentOffset_;
    std::memcpy(dest, data, size);
    offsets_[key] = currentOffset_;
    currentOffset_ += size;
    
    Header* header = static_cast<Header*>(shmPtr_);
    header->usedSize = currentOffset_;
    
    return true;
}

bool SharedMemory::read(const std::string& key, void* data, size_t size) {
    std::lock_guard<std::mutex> lock(shmMutex_);
    
    auto it = offsets_.find(key);
    if (it == offsets_.end()) {
        return false;
    }
    
    size_t offset = it->second;
    size_t* sizePtr = reinterpret_cast<size_t*>(static_cast<char*>(shmPtr_) + offset - sizeof(size_t));
    if (*sizePtr != size) {
        return false;
    }
    
    void* src = static_cast<char*>(shmPtr_) + offset;
    std::memcpy(data, src, size);
    return true;
}

bool SharedMemory::exists(const std::string& key) const {
    return offsets_.find(key) != offsets_.end();
}

}