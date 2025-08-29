#include "threading.hpp"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sched.h>
#endif

namespace platform {

bool pin_thread_to_core(int core_id) {
#ifdef _WIN32
    HANDLE current_thread = GetCurrentThread();
    DWORD_PTR affinity_mask = static_cast<DWORD_PTR>(1) << core_id;
    DWORD_PTR result = SetThreadAffinityMask(current_thread, affinity_mask);
    
    if (result == 0) {
        DWORD error = GetLastError();
        std::cerr << "Warning: Failed to pin thread to core " << core_id 
                  << ". Error: " << error << std::endl;
        return false;
    }
    
    std::cout << "Thread pinned to core " << core_id << std::endl;
    return true;
#else
    // Linux implementation
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);
    
    int result = pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
    if (result != 0) {
        std::cerr << "Warning: Failed to pin thread to core " << core_id 
                  << ". Error: " << result << std::endl;
        return false;
    }
    
    std::cout << "Thread pinned to core " << core_id << std::endl;
    return true;
#endif
}

bool set_high_thread_priority() {
#ifdef _WIN32
    HANDLE current_thread = GetCurrentThread();
    BOOL result = SetThreadPriority(current_thread, THREAD_PRIORITY_TIME_CRITICAL);
    
    if (!result) {
        DWORD error = GetLastError();
        std::cerr << "Warning: Could not set time-critical thread priority. "
                  << "Error: " << error << std::endl;
        // Try a lower priority level
        if (SetThreadPriority(current_thread, THREAD_PRIORITY_HIGHEST)) {
            std::cout << "Set thread priority to HIGHEST" << std::endl;
            return true;
        }
        return false;
    }
    
    std::cout << "Set thread priority to TIME_CRITICAL" << std::endl;
    return true;
#else
    // Linux implementation would use pthread_setschedparam
    std::cerr << "High priority setting not implemented for this platform" << std::endl;
    return false;
#endif
}

bool set_high_process_priority() {
#ifdef _WIN32
    HANDLE current_process = GetCurrentProcess();
    BOOL result = SetPriorityClass(current_process, HIGH_PRIORITY_CLASS);
    
    if (!result) {
        DWORD error = GetLastError();
        std::cerr << "Warning: Could not set high process priority. "
                  << "Error: " << error << " (may need admin privileges)" << std::endl;
        return false;
    }
    
    std::cout << "Set process priority to HIGH" << std::endl;
    return true;
#else
    return false;
#endif
}

int get_current_core() {
#ifdef _WIN32
    return static_cast<int>(GetCurrentProcessorNumber());
#else
    return sched_getcpu();
#endif
}

} // namespace platform
