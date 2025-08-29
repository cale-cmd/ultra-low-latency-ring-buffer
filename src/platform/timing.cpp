#include "timing.hpp"
#include <iostream>
#include <algorithm>  // For std::min/std::max

#ifdef _WIN32
#include <windows.h>
#pragma comment(lib, "winmm.lib") // For timeBeginPeriod/timeEndPeriod
#else
#include <chrono>
#include <time.h>
#endif

namespace platform {

#ifdef _WIN32
static LARGE_INTEGER frequency;
static bool timer_initialized = false;

void setup_high_resolution_timer() {
    // Get high-resolution performance counter frequency
    if (!QueryPerformanceFrequency(&frequency)) {
        std::cerr << "Error: High resolution timer not supported!" << std::endl;
        timer_initialized = false;
        return;
    }
    
    // Set minimum timer resolution to 1ms (from default ~15.625ms)
    TIMECAPS tc;
    if (timeGetDevCaps(&tc, sizeof(TIMECAPS)) == TIMERR_NOERROR) {
        UINT target_resolution = std::min(std::max(tc.wPeriodMin, (UINT)1), tc.wPeriodMax);
        if (timeBeginPeriod(target_resolution) == TIMERR_NOERROR) {
            std::cout << "Set Windows timer resolution to " 
                      << target_resolution << "ms" << std::endl;
        } else {
            std::cerr << "Warning: Could not set timer resolution" << std::endl;
        }
    }
    
    timer_initialized = true;
    std::cout << "High-resolution timer initialized successfully" << std::endl;
}

unsigned long long get_timestamp_ns() {
    if (!timer_initialized) {
        setup_high_resolution_timer();
    }
    
    LARGE_INTEGER counter;
    if (!QueryPerformanceCounter(&counter)) {
        return 0;
    }
    
    // Convert to nanoseconds
    return (static_cast<unsigned long long>(counter.QuadPart) * 1000000000ULL) 
           / static_cast<unsigned long long>(frequency.QuadPart);
}

void print_timer_info() {
    if (!timer_initialized) {
        setup_high_resolution_timer();
    }
    
    std::cout << "Windows Performance Counter Info:" << std::endl;
    std::cout << "  Frequency: " << frequency.QuadPart << " Hz" << std::endl;
    std::cout << "  Resolution: " << (1000000000.0 / frequency.QuadPart) << " nanoseconds" << std::endl;
}

#else
// Linux/POSIX implementation
void setup_high_resolution_timer() {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        std::cout << "Using CLOCK_MONOTONIC for high-resolution timing" << std::endl;
    } else {
        std::cout << "CLOCK_MONOTONIC not available, using std::chrono" << std::endl;
    }
}

unsigned long long get_timestamp_ns() {
#ifdef CLOCK_MONOTONIC
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return static_cast<unsigned long long>(ts.tv_sec) * 1000000000ULL 
               + static_cast<unsigned long long>(ts.tv_nsec);
    }
#endif
    
    // Fallback to std::chrono
    auto now = std::chrono::steady_clock::now();
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        now.time_since_epoch()).count();
    return static_cast<unsigned long long>(ns);
}

void print_timer_info() {
    std::cout << "Linux Timer Info:" << std::endl;
    std::cout << "  Using CLOCK_MONOTONIC or std::chrono::steady_clock" << std::endl;
    std::cout << "  Resolution: ~1 nanosecond" << std::endl;
}
#endif

} // namespace platform
