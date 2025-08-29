#ifndef PLATFORM_MEMORY_HPP
#define PLATFORM_MEMORY_HPP

#include <cstddef>

namespace platform {
    // Prefault memory region to prevent page faults
    void prefault_memory(void* ptr, size_t size);
    
    // Get system information
    int get_cpu_count();
    size_t get_available_memory();
    
    // Optional: Lock memory in RAM (requires privileges)
    bool lock_memory(void* ptr, size_t size);
    bool unlock_memory(void* ptr, size_t size);
}

#endif // PLATFORM_MEMORY_HPP
