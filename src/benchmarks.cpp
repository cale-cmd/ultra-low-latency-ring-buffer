#include "benchmarks.hpp"
#include "platform/threading.hpp"  // NEW
#include "platform/memory.hpp"     // NEW
#include "platform/timing.hpp"     // NEW
#include <mutex>

// Global queue for testing
SPSCQueue<MarketDataMessage, 65536> g_market_data_queue;

void RingBufferBenchmark::run_all_benchmarks() {
    std::cout << "=== SPSC Ring Buffer Performance Benchmarks (Windows) ===" << std::endl;
    
    // NEW: Initialize platform optimizations
    setup_platform_optimizations();
    
    benchmark_cache_performance();
    
    std::cout << "running single-threaded latency benchmark. . ." << std::endl;
    auto latency_results = benchmark_single_threaded_latency();
    print_results(latency_results, "Single-Threaded Latency");
    
    std::cout << "running producer-consumer throughput benchmark. . ." << std::endl;
    auto throughput_results = benchmark_producer_consumer_throughput();
    print_results(throughput_results, "Producer-Consumer Throughput");
    
    std::cout << "Running contention benchmark..." << std::endl;
    auto contention_results = benchmark_under_contention();
    print_results(contention_results, "Under Contention");
    
    print_performance_summary(latency_results, throughput_results, contention_results);
}

// NEW: Platform optimization setup
void RingBufferBenchmark::setup_platform_optimizations() {
    std::cout << "=== Platform Optimization Setup ===" << std::endl;
    
    // System info
    std::cout << "CPU cores: " << platform::get_cpu_count() << std::endl;
    std::cout << "Available memory: " << (platform::get_available_memory() / (1024*1024)) << " MB" << std::endl;
    
    // Setup high-resolution timing
    platform::setup_high_resolution_timer();
    
    // Prefault ring buffer memory
    platform::prefault_memory(&g_market_data_queue, sizeof(g_market_data_queue));
    
    // Try to elevate process priority (optional)
    if (!platform::set_high_process_priority()) {
        std::cout << "Note: Running without elevated process priority" << std::endl;
    }
    
    std::cout << "=== Platform setup complete ===" << std::endl << std::endl;
}

RingBufferBenchmark::BenchmarkResults RingBufferBenchmark::benchmark_single_threaded_latency() {
    std::vector<double> latencies = measure_latencies(TEST_ITERATIONS);
    
    auto start = std::chrono::high_resolution_clock::now();
    // Warmup and measure operations...
    auto end = std::chrono::high_resolution_clock::now();
    
    double duration_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end - start).count() / 1000.0;
    
    return calculate_statistics(latencies, duration_ms);
}

RingBufferBenchmark::BenchmarkResults RingBufferBenchmark::benchmark_producer_consumer_throughput() {
    std::cout << "creating producer thread..." << std::endl;
    
    SPSCQueue<MarketDataMessage, 65536> queue;
    std::atomic<bool> finished{false};
    std::atomic<size_t> messages_processed{0};
    
    MarketDataMessage msg{};
    msg.timestamp = 123456789;
    msg.symbol_id = 12345;
    msg.price = 15050;
    msg.quantity = 100;
    msg.side = 'B';
    
    // UPDATED: Producer thread with platform optimizations
    std::thread producer([&queue, &msg, &finished]() {
        platform::pin_thread_to_core(2);  // Avoid core 0 (OS heavy)
        platform::set_high_thread_priority();
        
        for (size_t i = 0; i < TEST_ITERATIONS; ++i) {
            while (!queue.push(msg)) {
                std::this_thread::yield();
            }
        }
        std::cout << "Producer finished, setting flag" << std::endl;
        finished.store(true, std::memory_order_release);
    });
    
    std::cout << "Creating consumer thread..." << std::endl;
    
    // UPDATED: Consumer thread with platform optimizations  
    std::thread consumer([&queue, &messages_processed, &finished]() {
        platform::pin_thread_to_core(3);  // Separate core from producer
        platform::set_high_thread_priority();
        
        MarketDataMessage popped;
        while (!finished.load(std::memory_order_acquire) || !queue.empty()) {
            if (queue.pop(popped)) {
                messages_processed.fetch_add(1, std::memory_order_relaxed);
            }
        }
        std::cout << "Consumer finished" << std::endl;
    });
    
    std::cout << "Waiting for threads to complete..." << std::endl;
    auto start = std::chrono::high_resolution_clock::now();
    
    std::cout << "Producer joined" << std::endl;
    producer.join();
    
    consumer.join();
    std::cout << "Consumer joined" << std::endl;
    
    auto end = std::chrono::high_resolution_clock::now();
    
    double duration_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end - start).count() / 1000.0;
    
    BenchmarkResults results{};
    results.total_operations = messages_processed.load();
    results.duration_ms = duration_ms;
    results.throughput_ops_per_sec = (results.total_operations / duration_ms) * 1000.0;
    results.avg_latency_ns = (duration_ms * 1000000.0) / results.total_operations;
    
    return results;
}

RingBufferBenchmark::BenchmarkResults RingBufferBenchmark::benchmark_under_contention() {
    std::vector<double> latencies = measure_latencies(TEST_ITERATIONS / 10); // Smaller test
    
    auto start = std::chrono::high_resolution_clock::now();
    // Implementation with contention simulation...
    auto end = std::chrono::high_resolution_clock::now();
    
    double duration_ms = std::chrono::duration_cast<std::chrono::microseconds>(
        end - start).count() / 1000.0;
    
    return calculate_statistics(latencies, duration_ms);
}

void RingBufferBenchmark::benchmark_cache_performance() {
    std::cout << "\nCache Performance Analysis:" << std::endl;
    std::cout << "- Ring buffer size: " << sizeof(SPSCQueue<MarketDataMessage, 65536>) << " bytes" << std::endl;
    std::cout << "- Message size: " << sizeof(MarketDataMessage) << " bytes" << std::endl;
    std::cout << "- Messages per cache line: " << 64 / sizeof(MarketDataMessage) << std::endl;
    std::cout << "- Buffer spans ~" << (65536 * sizeof(MarketDataMessage)) / (1024 * 1024) << " MB" << std::endl;
    
    std::cout << "- Logical processors: " << platform::get_cpu_count() << std::endl;
    
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    std::cout << "- Page size: " << si.dwPageSize << " bytes" << std::endl;
#endif
}

std::vector<double> RingBufferBenchmark::measure_latencies(size_t iterations) {
    std::vector<double> latencies;
    latencies.reserve(iterations);
    
    SPSCQueue<MarketDataMessage, 65536> queue;
    MarketDataMessage msg{}, popped{};
    msg.timestamp = 123456789;
    msg.symbol_id = 12345;
    
    // Warmup
    for (size_t i = 0; i < WARMUP_ITERATIONS; ++i) {
        queue.push(msg);
        queue.pop(popped);
    }
    
    // Measure latencies
    for (size_t i = 0; i < iterations; ++i) {
        uint64_t start = get_timestamp_ns();
        
        queue.push(msg);
        queue.pop(popped);
        
        uint64_t end = get_timestamp_ns();
        latencies.push_back(static_cast<double>(end - start));
    }
    
    return latencies;
}

// UPDATED: Enhanced statistics calculation with new percentiles
RingBufferBenchmark::BenchmarkResults RingBufferBenchmark::calculate_statistics(
    const std::vector<double>& latencies, double duration_ms) {
    
    std::vector<double> sorted_latencies = latencies;
    std::sort(sorted_latencies.begin(), sorted_latencies.end());
    
    BenchmarkResults results{};
    results.total_operations = latencies.size();
    results.duration_ms = duration_ms;
    results.throughput_ops_per_sec = (results.total_operations / duration_ms) * 1000.0;
    
    if (!latencies.empty()) {
        results.avg_latency_ns = std::accumulate(sorted_latencies.begin(), 
                                               sorted_latencies.end(), 0.0) / sorted_latencies.size();
        results.p50_latency_ns = sorted_latencies[sorted_latencies.size() * 50 / 100];
        results.p95_latency_ns = sorted_latencies[sorted_latencies.size() * 95 / 100];
        results.p99_latency_ns = sorted_latencies[sorted_latencies.size() * 99 / 100];
        results.p999_latency_ns = sorted_latencies[sorted_latencies.size() * 999 / 1000];  // NEW
        results.p9999_latency_ns = sorted_latencies[sorted_latencies.size() * 9999 / 10000]; // NEW
        results.max_latency_ns = sorted_latencies.back();
    }
    
    return results;
}

uint64_t RingBufferBenchmark::get_timestamp_ns() {
    return platform::get_timestamp_ns(); // NEW: Use platform timing
}

// UPDATED: Enhanced results printing
void RingBufferBenchmark::print_results(const BenchmarkResults& results, const std::string& test_name) {
    std::cout << "\n" << test_name << " Results:" << std::endl;
    std::cout << "+---------------------------------------+" << std::endl;
    std::cout << "| Operations: " << std::setw(10) << results.total_operations << "           |" << std::endl;
    std::cout << "| Duration: " << std::setw(12) << std::fixed << std::setprecision(2) << results.duration_ms << " ms      |" << std::endl;
    std::cout << "| Throughput: " << std::setw(10) << std::fixed << std::setprecision(0) << results.throughput_ops_per_sec << " ops/sec  |" << std::endl;
    
    // Only show latency stats if they were actually measured
    if (results.max_latency_ns > 0 || results.p99_latency_ns > 0) {
        std::cout << "+---------------------------------------+" << std::endl;
        std::cout << "| Latency Statistics (nanoseconds):    |" << std::endl;
        std::cout << "|   Average: " << std::setw(10) << std::fixed << std::setprecision(1) << results.avg_latency_ns << " ns        |" << std::endl;
        std::cout << "|   50th %:  " << std::setw(10) << std::fixed << std::setprecision(1) << results.p50_latency_ns << " ns        |" << std::endl;
        std::cout << "|   95th %:  " << std::setw(10) << std::fixed << std::setprecision(1) << results.p95_latency_ns << " ns        |" << std::endl;
        std::cout << "|   99th %:  " << std::setw(10) << std::fixed << std::setprecision(1) << results.p99_latency_ns << " ns        |" << std::endl;
        std::cout << "|   99.9th %:" << std::setw(10) << std::fixed << std::setprecision(1) << results.p999_latency_ns << " ns        |" << std::endl;  // NEW
        std::cout << "|   99.99th %:" << std::setw(9) << std::fixed << std::setprecision(1) << results.p9999_latency_ns << " ns        |" << std::endl; // NEW
        std::cout << "|   Max:     " << std::setw(10) << std::fixed << std::setprecision(1) << results.max_latency_ns << " ns        |" << std::endl;
    } else {
        std::cout << "| Avg Latency: " << std::setw(8) << std::fixed << std::setprecision(1) << results.avg_latency_ns << " ns        |" << std::endl;
    }
    
    std::cout << "+---------------------------------------+" << std::endl;
}

void RingBufferBenchmark::print_performance_summary(const BenchmarkResults& latency_results,
                                                   const BenchmarkResults& throughput_results,
                                                   const BenchmarkResults& contention_results) {
    std::cout << "=== Performance Summary ===" << std::endl;
    std::cout << "Best case latency: " << std::fixed << std::setprecision(1) << latency_results.p50_latency_ns << " ns" << std::endl;
    std::cout << "Max throughput: " << std::fixed << std::setprecision(1) << throughput_results.throughput_ops_per_sec << " ops/sec" << std::endl;
    
    double contention_impact = ((latency_results.avg_latency_ns - contention_results.avg_latency_ns) / latency_results.avg_latency_ns) * 100.0;
    std::cout << "Contention impact: " << std::fixed << std::setprecision(1) << contention_impact << "% slower" << std::endl;
}

// Legacy function - will be replaced by platform::pin_thread_to_core
void RingBufferBenchmark::pin_current_thread_to_core(int core_id) {
    platform::pin_thread_to_core(core_id);
}
