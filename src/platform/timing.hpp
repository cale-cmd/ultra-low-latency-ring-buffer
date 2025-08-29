#ifndef PLATFORM_TIMING_HPP
#define PLATFORM_TIMING_HPP

namespace platform {
    // Setup high-resolution timer system
    void setup_high_resolution_timer();
    
    // Get current timestamp in nanoseconds
    unsigned long long get_timestamp_ns();
    
    // Get timer frequency information
    void print_timer_info();
}

#endif // PLATFORM_TIMING_HPP
