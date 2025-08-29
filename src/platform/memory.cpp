#include "memory.hpp"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/sysinfo.h>
#endif

namespace platform {

void prefault_memory(void* ptr, size_t size) {
    if (!ptr || size == 0) return;
    
    volatile char* char_ptr = static_cast<volatile char*>(ptr);
    const size_t page_size = 4096; // Standard 4KB page size
    
    std::cout << "Prefaulting " << size << " bytes (" 
              << (size / page_size) << " pages)..." << std::endl;
    
    // Touch every page to force allocation
    for (size_t i = 0; i < size; i += page_size) {
        // Read to cause page fault
        volatile char dummy = char_ptr[i];
        (void)dummy; // Suppress unused variable warning
    }
    
    // Touch the last byte if not aligned to page boundary
    if (size % page_size != 0) {
        volatile char dummy = char_ptr[size - 1];
        (void)dummy;
    }
    
    std::cout << "Memory prefaulting complete." << std::endl;
}

int get_cpu_count() {
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return static_cast<int>(si.dwNumberOfProcessors);
#else
    return static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN));
#endif
}

size_t get_available_memory() {
#ifdef _WIN32
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) {
        return static_cast<size_t>(status.ullAvailPhys);
    }
    return 0;
#else
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        return static_cast<size_t>(info.freeram * info.mem_unit);
    }
    return 0;
#endif
}

bool lock_memory(void* ptr, size_t size) {
#ifdef _WIN32
    BOOL result = VirtualLock(ptr, size);
    if (!result) {
        DWORD error = GetLastError();
        std::cerr << "Warning: Failed to lock " << size 
                  << " bytes in memory. Error: " << error << std::endl;
        return false;
    }
    std::cout << "Locked " << size << " bytes in memory" << std::endl;
    return true;
#else
    // Linux implementation would use mlock()
    std::cerr << "Memory locking not implemented for this platform" << std::endl;
    return false;
#endif
}

bool unlock_memory(void* ptr, size_t size) {
#ifdef _WIN32
    BOOL result = VirtualUnlock(ptr, size);
    if (!result) {
        DWORD error = GetLastError();
        std::cerr << "Warning: Failed to unlock memory. Error: " << error << std::endl;
        return false;
    }
    return true;
#else
    return false;
#endif
}

} // namespace platform
