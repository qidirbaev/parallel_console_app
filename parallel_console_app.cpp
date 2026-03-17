// ============================================================================
//  parallel_console_app.cpp — Parallel Mandelbrot MPI Benchmarking
//  Entry point: runs static and/or dynamic strategies, saves timing results
// ============================================================================
#include "benchmark.h"
#include "dynamic_mpi.h"
#include "mandelbrot.h"
#include "static_mpi.h"
#include <iostream>
#include <mpi.h>
#include <string>

// ---- Configuration ----
static const int IMAGE_WIDTH = 2048;
static const int IMAGE_HEIGHT = 2048;
static const char *RESULTS_FILE = "benchmark_results.txt";

// ---------------------------------------------------------------------------
//  parse_mode — determine which strategy to run from command-line args
//  Returns: "static", "dynamic", "both", or "summary"
// ---------------------------------------------------------------------------
std::string parse_mode(int argc, char **argv) {
  for (int i = 1; i < argc; i++) {
    if (std::string(argv[i]) == "--mode" && i + 1 < argc) {
      return std::string(argv[i + 1]);
    }
    if (std::string(argv[i]) == "--summary") {
      return "summary";
    }
    if (std::string(argv[i]) == "--clear") {
      return "clear";
    }
  }
  return "both"; // default
}

// ============================================================================
//  main
// ============================================================================
int main(int argc, char **argv) {
  MPI_Init(&argc, &argv);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  std::string mode = parse_mode(argc, argv);

  // ---- Summary mode: just print the table (no MPI needed) ----
  if (mode == "summary") {
    if (rank == 0) {
      std::cout << "\n  [Stage 6] Loading benchmark results...\n";
      auto results = load_results(RESULTS_FILE);
      if (results.empty()) {
        std::cout << "  [ERROR] No results found in " << RESULTS_FILE << "\n";
        std::cout << "  Run benchmarks first with: mpiexec -n <N> program.exe "
                     "--mode both\n";
      } else {
        print_comparison_table(results, IMAGE_WIDTH);
      }
    }
    MPI_Finalize();
    return 0;
  }

  // ---- Clear mode: reset results file ----
  if (mode == "clear") {
    if (rank == 0) {
      clear_results(RESULTS_FILE);
      std::cout << "  [INFO] Results file cleared: " << RESULTS_FILE << "\n";
    }
    MPI_Finalize();
    return 0;
  }

  // ---- Print header ----
  if (rank == 0) {
    std::cout << "\n";
    std::cout
        << "************************************************************\n";
    std::cout
        << "*   PARALLEL MANDELBROT SET — MPI BENCHMARK                *\n";
    std::cout << "*   Image: " << IMAGE_WIDTH << "x" << IMAGE_HEIGHT
              << " | Max iterations: " << MAX_ITER << "            *\n";
    std::cout << "*   Processes: " << size << " | Mode: " << mode
              << "                            \n";
    std::cout
        << "************************************************************\n";
  }

  // ---- Run Static Strategy ----
  if (mode == "static" || mode == "both") {
    double static_time = run_static(IMAGE_WIDTH, IMAGE_HEIGHT, MAX_ITER,
                                    "mandelbrot_static.ppm");

    if (rank == 0) {
      BenchmarkResult result;
      result.strategy = "Static";
      result.num_procs = size;
      result.time_seconds = static_time;
      save_result(RESULTS_FILE, result);
      std::cout << "  >> Result saved to " << RESULTS_FILE << "\n\n";
    }

    MPI_Barrier(MPI_COMM_WORLD);
  }

  // ---- Run Dynamic Strategy ----
  if (mode == "dynamic" || mode == "both") {
    double dynamic_time = run_dynamic(IMAGE_WIDTH, IMAGE_HEIGHT, MAX_ITER,
                                      "mandelbrot_dynamic.ppm");

    if (rank == 0) {
      BenchmarkResult result;
      result.strategy = "Dynamic";
      result.num_procs = size;
      result.time_seconds = dynamic_time;
      save_result(RESULTS_FILE, result);
      std::cout << "  >> Result saved to " << RESULTS_FILE << "\n\n";
    }

    MPI_Barrier(MPI_COMM_WORLD);
  }

  // ---- Print summary if we have enough data ----
  if (rank == 0) {
    auto results = load_results(RESULTS_FILE);
    if (results.size() >= 2) {
      std::cout << "\n  [Stage 6] Current benchmark results so far:\n";
      print_comparison_table(results, IMAGE_WIDTH);
    }
  }

  MPI_Finalize();
  return 0;
}