#pragma once
// ============================================================================
//  benchmark.h — Timing result storage, I/O, and comparison table printer
// ============================================================================
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <algorithm>

// ---------------------------------------------------------------------------
//  BenchmarkResult — one timing measurement from a single run
// ---------------------------------------------------------------------------
struct BenchmarkResult {
    std::string strategy;   // "Static" or "Dynamic"
    int         num_procs;
    double      time_seconds;
};

// ---------------------------------------------------------------------------
//  save_result — append one CSV line to the results file
// ---------------------------------------------------------------------------
inline void save_result(const std::string& filename, const BenchmarkResult& result) {
    std::ofstream file(filename, std::ios::app);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Could not open results file: " << filename << std::endl;
        return;
    }
    file << result.strategy << "," << result.num_procs << ","
         << std::fixed << std::setprecision(4) << result.time_seconds << "\n";
    file.close();
}

// ---------------------------------------------------------------------------
//  load_results — read all results from the CSV file
// ---------------------------------------------------------------------------
inline std::vector<BenchmarkResult> load_results(const std::string& filename) {
    std::vector<BenchmarkResult> results;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Could not open results file: " << filename << std::endl;
        return results;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        BenchmarkResult r;
        std::string procs_str, time_str;

        std::getline(ss, r.strategy, ',');
        std::getline(ss, procs_str, ',');
        std::getline(ss, time_str, ',');

        r.num_procs = std::stoi(procs_str);
        r.time_seconds = std::stod(time_str);
        results.push_back(r);
    }
    file.close();
    return results;
}

// ---------------------------------------------------------------------------
//  clear_results — wipe the results file for a fresh benchmark run
// ---------------------------------------------------------------------------
inline void clear_results(const std::string& filename) {
    std::ofstream file(filename, std::ios::trunc);
    file.close();
}

// ---------------------------------------------------------------------------
//  compute_speedup / compute_efficiency
// ---------------------------------------------------------------------------
inline double compute_speedup(double t1, double tn) {
    if (tn <= 0.0) return 0.0;
    return t1 / tn;
}

inline double compute_efficiency(double speedup, int n) {
    if (n <= 0) return 0.0;
    return (speedup / n) * 100.0;
}

// ---------------------------------------------------------------------------
//  print_comparison_table — Stage 6 formatted output
// ---------------------------------------------------------------------------
inline void print_comparison_table(const std::vector<BenchmarkResult>& results, int image_size) {
    // Find baseline times (n=1) for each strategy
    double t1_static = -1.0, t1_dynamic = -1.0;
    for (const auto& r : results) {
        if (r.num_procs == 1) {
            if (r.strategy == "Static")  t1_static  = r.time_seconds;
            if (r.strategy == "Dynamic") t1_dynamic = r.time_seconds;
        }
    }

    std::cout << "\n";
    std::cout << "============================================================\n";
    std::cout << "  BENCHMARK RESULTS - Mandelbrot " << image_size << "x" << image_size << "\n";
    std::cout << "============================================================\n";
    std::cout << "  Strategy       | Processes | Time (s) | Speedup | Efficiency\n";
    std::cout << "  ---------------------------------------------------------------\n";

    // Sort: Static first (by proc count), then Dynamic (by proc count)
    std::vector<BenchmarkResult> sorted = results;
    std::sort(sorted.begin(), sorted.end(), [](const BenchmarkResult& a, const BenchmarkResult& b) {
        if (a.strategy != b.strategy) return a.strategy < b.strategy;  // D before S? No — Static < Dynamic alphabetically... wait
        return a.num_procs < b.num_procs;
    });

    // We want Static first, then Dynamic. "Static" > "Dynamic" alphabetically, so reverse.
    // Actually let's just do two passes.
    auto print_strategy = [&](const std::string& strategy_name, double t1) {
        for (const auto& r : sorted) {
            if (r.strategy != strategy_name) continue;
            double speedup = (t1 > 0.0) ? compute_speedup(t1, r.time_seconds) : 0.0;
            double efficiency = compute_efficiency(speedup, r.num_procs);

            // Build speedup string with 'x' suffix
            std::ostringstream spd;
            spd << std::fixed << std::setprecision(2) << speedup << "x";

            std::cout << "  " << std::left << std::setw(15) << r.strategy
                      << "| " << std::setw(10) << r.num_procs
                      << "| " << std::fixed << std::setprecision(2) << std::setw(9) << r.time_seconds
                      << "| " << std::setw(8) << spd.str()
                      << "| " << std::setprecision(1) << efficiency << "%\n";
        }
    };

    print_strategy("Static", t1_static);
    print_strategy("Dynamic", t1_dynamic);

    std::cout << "============================================================\n";
    std::cout << std::endl;
}
