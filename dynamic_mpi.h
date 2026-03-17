#pragma once
// ============================================================================
//  dynamic_mpi.h — Dynamic master-worker work pool with MPI_Send/MPI_Recv
// ============================================================================
#include <mpi.h>
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include "mandelbrot.h"
#include "ppm_writer.h"

// Tag scheme for master-worker communication
static const int TAG_WORK_REQUEST    = 1;
static const int TAG_WORK_ASSIGNMENT = 2;
static const int TAG_WORK_RESULT     = 3;
static const int TAG_TERMINATE       = 4;

// ---------------------------------------------------------------------------
//  run_dynamic — execute dynamic master-worker strategy
//  Returns the wall-clock time (seconds) measured on rank 0.
// ---------------------------------------------------------------------------
inline double run_dynamic(int width, int height, int max_iter,
                          const std::string& output_filename) {
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Broadcast image parameters to all processes
    int params[3] = { width, height, max_iter };
    MPI_Bcast(params, 3, MPI_INT, 0, MPI_COMM_WORLD);
    width    = params[0];
    height   = params[1];
    max_iter = params[2];

    MPI_Barrier(MPI_COMM_WORLD);
    if (rank == 0) {
        std::cout << "\n============================================================\n";
        std::cout << "  [DYNAMIC WORK POOL] Master-Worker Strategy\n";
        std::cout << "============================================================\n";
    }
    MPI_Barrier(MPI_COMM_WORLD);

    double t_start = MPI_Wtime();

    if (size == 1) {
        // ---- Special case: single process does all work ----
        std::vector<unsigned char> image(width * height * 3);

        std::cout << "  [Stage 4] Single process mode — computing all "
                  << height << " rows locally\n";

        for (int row = 0; row < height; row++) {
            compute_row(row, width, height, &image[row * width * 3]);
        }

        double t_end = MPI_Wtime();
        double total_time = t_end - t_start;

        write_ppm(output_filename, image.data(), width, height);

        std::cout << "\n  [Stage 5] Dynamic strategy completed.\n";
        std::cout << "  >> Total time: " << std::fixed << std::setprecision(4)
                  << total_time << "s (1 process)\n";
        std::cout << "  >> Image written: " << output_filename << "\n";
        std::cout << "============================================================\n";

        return total_time;
    }

    // ========================================================================
    //  Multi-process master-worker
    // ========================================================================
    if (rank == 0) {
        // ---- MASTER ----
        std::vector<unsigned char> image(width * height * 3);
        std::vector<unsigned char> row_buffer(width * 3);
        int next_row = 0;
        int rows_received = 0;

        std::cout << "  [Stage 4] Dynamic row assignments:\n";

        // Send initial work to each worker
        for (int worker = 1; worker < size && next_row < height; worker++) {
            MPI_Send(&next_row, 1, MPI_INT, worker, TAG_WORK_ASSIGNMENT, MPI_COMM_WORLD);
            std::cout << "  >> Assigned row " << next_row << " -> Process " << worker << "\n";
            next_row++;
        }

        // Receive results and distribute more work
        while (rows_received < height) {
            MPI_Status status;
            int completed_row;

            // Receive the row index first
            MPI_Recv(&completed_row, 1, MPI_INT, MPI_ANY_SOURCE, TAG_WORK_RESULT,
                     MPI_COMM_WORLD, &status);
            int source = status.MPI_SOURCE;

            // Receive the row pixel data
            MPI_Recv(row_buffer.data(), width * 3, MPI_UNSIGNED_CHAR, source,
                     TAG_WORK_RESULT, MPI_COMM_WORLD, &status);

            // Copy row into the image
            std::copy(row_buffer.begin(), row_buffer.end(),
                      &image[completed_row * width * 3]);
            rows_received++;

            // Send more work or terminate
            if (next_row < height) {
                MPI_Send(&next_row, 1, MPI_INT, source, TAG_WORK_ASSIGNMENT, MPI_COMM_WORLD);
                if (next_row % 200 == 0 || next_row == height - 1) {
                    std::cout << "  >> Assigned row " << next_row
                              << " -> Process " << source << "\n";
                }
                next_row++;
            } else {
                // No more work — send termination signal
                int term = -1;
                MPI_Send(&term, 1, MPI_INT, source, TAG_TERMINATE, MPI_COMM_WORLD);
            }
        }

        double t_end = MPI_Wtime();
        double total_time = t_end - t_start;

        write_ppm(output_filename, image.data(), width, height);

        std::cout << "\n  [Stage 5] Dynamic strategy completed.\n";
        std::cout << "  >> Total time: " << std::fixed << std::setprecision(4)
                  << total_time << "s (" << size << " processes)\n";
        std::cout << "  >> Image written: " << output_filename << "\n";
        std::cout << "============================================================\n";

        return total_time;

    } else {
        // ---- WORKER ----
        std::vector<unsigned char> row_buffer(width * 3);
        int rows_computed = 0;
        double local_start = MPI_Wtime();

        while (true) {
            MPI_Status status;
            int row;
            MPI_Recv(&row, 1, MPI_INT, 0, MPI_ANY_TAG, MPI_COMM_WORLD, &status);

            if (status.MPI_TAG == TAG_TERMINATE || row < 0) {
                break;  // No more work
            }

            // Compute the row
            compute_row(row, width, height, row_buffer.data());
            rows_computed++;

            // Send result back: row index + pixel data
            MPI_Send(&row, 1, MPI_INT, 0, TAG_WORK_RESULT, MPI_COMM_WORLD);
            MPI_Send(row_buffer.data(), width * 3, MPI_UNSIGNED_CHAR, 0,
                     TAG_WORK_RESULT, MPI_COMM_WORLD);
        }

        double local_end = MPI_Wtime();
        double local_time = local_end - local_start;
        // Workers don't print in dynamic mode right now.
    }

    // Return 0 for workers (only rank 0's return value matters)
    return 0.0;
}
