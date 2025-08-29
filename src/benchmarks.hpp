#ifndef BENCHMARK_HPP
#define BENCHMARK_HPP

#include <chrono>
#include <vector>
#include <thread>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <atomic>
#ifdef _WIN32
#include <windows.h>
#endif
#include "ring_buffer.hpp"

class RingBufferBenchmark {
private:
    static constexpr size_t WARMUP_ITERATIONS = 10000;
    static constexpr size_t TEST_ITERATIONS = 1000000000; // 1B iterations
    
public:
    struct BenchmarkResults {
        double avg_latency_ns;
        double p50_latency_ns;
        double p95_latency_ns;
        double p99_latency_ns;
        double p999_latency_ns;   // 99.9th percentile (NEW)
        double p9999_latency_ns;  // 99.99th percentile (NEW)
        double max_latency_ns;
        double throughput_ops_per_sec;
        size_t total_operations;
        double duration_ms;
    };
    
    // Core benchmark functions
    BenchmarkResults benchmark_single_threaded_latency();
    BenchmarkResults benchmark_producer_consumer_throughput();
    BenchmarkResults benchmark_under_contention();
    void benchmark_cache_performance();
    
    // Utility functions
    void print_results(const BenchmarkResults& results, const std::string& test_name);
    void run_all_benchmarks();
    void setup_platform_optimizations(); // NEW
    void print_performance_summary(const BenchmarkResults& latency_results,
                                 const BenchmarkResults& throughput_results,
                                 const BenchmarkResults& contention_results);
    
private:
    std::vector<double> measure_latencies(size_t iterations);
    BenchmarkResults calculate_statistics(const std::vector<double>& latencies, 
                                        double duration_ms);
    uint64_t get_timestamp_ns();
    void pin_current_thread_to_core(int core_id); // Will be replaced by platform::
};

#endif // BENCHMARK_HPP
