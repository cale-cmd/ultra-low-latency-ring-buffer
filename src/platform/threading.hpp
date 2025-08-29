#ifndef PLATFORM_THREADING_HPP
#define PLATFORM_THREADING_HPP

namespace platform {
    // Safe thread pinning with error handling
    bool pin_thread_to_core(int core_id);
    
    // Safe priority elevation
    bool set_high_thread_priority();
    
    // Process-wide priority (requires admin)
    bool set_high_process_priority();
    
    // Verify current thread placement
    int get_current_core();
}

#endif // PLATFORM_THREADING_HPP
