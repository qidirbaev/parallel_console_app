#pragma once
// ============================================================================
//  static_mpi.h — Static row-strip decomposition with MPI_Gather
// ============================================================================
#include "mandelbrot.h"
#include "ppm_writer.h"
#include <iomanip>
#include <iostream>
#include <mpi.h>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
//  run_static — execute static decomposition strategy
//  Returns the wall-clock time (seconds) measured on rank 0.
// ---------------------------------------------------------------------------
inline double run_static(int width, int height, int max_iter,
                         const std::string &output_filename) {
  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  // Broadcast image parameters to all processes
  int params[3] = {width, height, max_iter};
  MPI_Bcast(params, 3, MPI_INT, 0, MPI_COMM_WORLD);
  width = params[0];
  height = params[1];
  max_iter = params[2];

  // Compute row assignments for each process
  int rows_per_proc = height / size;
  int remainder = height % size;

  int my_start_row =
      rank * rows_per_proc + (rank < remainder ? rank : remainder);
  int my_num_rows = rows_per_proc + (rank < remainder ? 1 : 0);
  int my_end_row = my_start_row + my_num_rows - 1;

  // ---- Stage 1: Print process assignments ----
  // Use barrier + sequential printing for clean output
  MPI_Barrier(MPI_COMM_WORLD);
  if (rank == 0) {
    std::cout
        << "\n============================================================\n";
    std::cout << "  [STATIC DECOMPOSITION] Process Assignments\n";
    std::cout
        << "============================================================\n";
  }
  MPI_Barrier(MPI_COMM_WORLD);

  for (int p = 0; p < size; p++) {
    if (rank == p) {
      std::cout << "  [Stage 1] Process " << rank << ": rows " << my_start_row
                << " - " << my_end_row << " (" << my_num_rows << " rows)"
                << std::endl;
    }
    MPI_Barrier(MPI_COMM_WORLD);
  }

  // ---- Computation phase ----
  MPI_Barrier(MPI_COMM_WORLD);
  double t_start = MPI_Wtime();
  double local_start = MPI_Wtime();

  // Allocate local buffer for this process's rows
  // Use the maximum row count for MPI_Gather (all must send same size)
  int max_rows = rows_per_proc + (remainder > 0 ? 1 : 0);
  std::vector<unsigned char> local_buffer(max_rows * width * 3, 0);

  // Compute pixels for assigned rows
  for (int i = 0; i < my_num_rows; i++) {
    compute_row(my_start_row + i, width, height, &local_buffer[i * width * 3]);
  }

  double local_end = MPI_Wtime();
  double local_time = local_end - local_start;

  // ---- Stage 2: Print per-process completion times ----
  MPI_Barrier(MPI_COMM_WORLD);
  if (rank == 0) {
    std::cout << "\n  [Stage 2] Per-process computation times:\n";
  }
  MPI_Barrier(MPI_COMM_WORLD);

  for (int p = 0; p < size; p++) {
    if (rank == p) {
      std::cout << "  Process " << rank << ": " << std::fixed
                << std::setprecision(4) << local_time << "s"
                << " (" << my_num_rows << " rows)" << std::endl;
    }
    MPI_Barrier(MPI_COMM_WORLD);
  }

  // ---- Gather all strips to rank 0 ----
  // Each process sends max_rows * width * 3 bytes (padded)
  int send_count = max_rows * width * 3;
  std::vector<unsigned char> global_buffer;
  if (rank == 0) {
    global_buffer.resize(size * send_count, 0);
  }

  MPI_Gather(local_buffer.data(), send_count, MPI_UNSIGNED_CHAR,
             global_buffer.data(), send_count, MPI_UNSIGNED_CHAR, 0,
             MPI_COMM_WORLD);

  double t_end = MPI_Wtime();
  double total_time = t_end - t_start;

  // ---- Stage 3: Write image and report ----
  if (rank == 0) {
    // Reconstruct the image from gathered strips
    std::vector<unsigned char> image(width * height * 3, 0);

    for (int p = 0; p < size; p++) {
      int p_start_row = p * rows_per_proc + (p < remainder ? p : remainder);
      int p_num_rows = rows_per_proc + (p < remainder ? 1 : 0);

      for (int r = 0; r < p_num_rows; r++) {
        int src_offset = p * send_count + r * width * 3;
        int dst_offset = (p_start_row + r) * width * 3;
        std::copy(&global_buffer[src_offset],
                  &global_buffer[src_offset + width * 3], &image[dst_offset]);
      }
    }

    write_ppm(output_filename, image.data(), width, height);

    std::cout << "\n  [Stage 3] Static strategy completed.\n";
    std::cout << "  >> Total time: " << std::fixed << std::setprecision(4)
              << total_time << "s (" << size << " processes)\n";
    std::cout << "  >> Image written: " << output_filename << "\n";
    std::cout
        << "============================================================\n";
  }

  return total_time;
}
