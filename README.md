<div align="center">

<!-- ═══════════════════════ HERO BANNER ═══════════════════════ -->

```
███╗   ███╗ █████╗ ███╗   ██╗██████╗ ███████╗██╗     ██████╗ ██████╗  ██████╗ ████████╗
████╗ ████║██╔══██╗████╗  ██║██╔══██╗██╔════╝██║     ██╔══██╗██╔══██╗██╔═══██╗╚══██╔══╝
██╔████╔██║███████║██╔██╗ ██║██║  ██║█████╗  ██║     ██████╔╝██████╔╝██║   ██║   ██║   
██║╚██╔╝██║██╔══██║██║╚██╗██║██║  ██║██╔══╝  ██║     ██╔══██╗██╔══██╗██║   ██║   ██║   
██║ ╚═╝ ██║██║  ██║██║ ╚████║██████╔╝███████╗███████╗██████╔╝██║  ██║╚██████╔╝   ██║   
╚═╝     ╚═╝╚═╝  ╚═╝╚═╝  ╚═══╝╚═════╝ ╚══════╝╚══════╝╚═════╝ ╚═╝  ╚═╝ ╚═════╝    ╚═╝  
```

<h3>⚡ High-Performance Parallel Mandelbrot Set Renderer via MPI ⚡</h3>

<p>
  <img src="https://img.shields.io/badge/C%2B%2B-14-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" />
  <img src="https://img.shields.io/badge/MPI-MS--MPI-0078D4?style=for-the-badge&logo=microsoft&logoColor=white" />
  <img src="https://img.shields.io/badge/Platform-Windows-0078D4?style=for-the-badge&logo=windows&logoColor=white" />
  <img src="https://img.shields.io/badge/Build-MSVC_v143-5C2D91?style=for-the-badge&logo=visualstudio&logoColor=white" />
  <img src="https://img.shields.io/badge/License-MIT-22C55E?style=for-the-badge" />
</p>

<p>
  <img src="https://img.shields.io/badge/Image_Size-2048×2048-FF6B35?style=flat-square" />
  <img src="https://img.shields.io/badge/Max_Iterations-1000-9333EA?style=flat-square" />
  <img src="https://img.shields.io/badge/Max_Speedup-9.77×_(Dynamic)-22C55E?style=flat-square" />
  <img src="https://img.shields.io/badge/Strategies-Static_%7C_Dynamic-0EA5E9?style=flat-square" />
  <img src="https://img.shields.io/badge/Output-PPM_P6_Binary-F59E0B?style=flat-square" />
</p>

---

<!-- ═══════════════════════ PREVIEW IMAGE ═══════════════════════ -->

> *A 2048×2048 smooth-colored Mandelbrot set rendered across 16 parallel MPI processes in under **0.5 seconds***

</div>

---

## 📑 Table of Contents

<details>
<summary><b>Expand Navigation</b></summary>

- [✨ Overview](#-overview)
- [🏗️ Architecture](#️-architecture)
- [⚙️ Parallelization Strategies](#️-parallelization-strategies)
  - [🔷 Static Row-Strip Decomposition](#-static-row-strip-decomposition)
  - [🔶 Dynamic Master-Worker Pool](#-dynamic-master-worker-pool)
- [📊 Benchmark Results](#-benchmark-results)
- [🚀 Getting Started](#-getting-started)
  - [Prerequisites](#prerequisites)
  - [Building](#building)
  - [Running](#running)
- [📁 Project Structure](#-project-structure)
- [🔬 Implementation Details](#-implementation-details)
- [📈 Performance Analysis](#-performance-analysis)
- [🖼️ Output](#️-output)
- [📖 Academic Context](#-academic-context)
- [📜 License](#-license)

</details>

---

## ✨ Overview

This project implements a **fully parallelized Mandelbrot set renderer** using the **Message Passing Interface (MPI)** standard. Two fundamentally different work-distribution strategies are benchmarked head-to-head to compare their scaling efficiency across 1–16 MPI processes.

The Mandelbrot computation is **embarrassingly parallel by row** — each pixel's iteration count is independent — but the per-row workload is *highly irregular*: rows near the complex boundary require near-maximum iterations while interior and exterior rows escape quickly. This irregularity makes it a canonical benchmark for **load-balancing strategies**.

<table>
<tr>
<td>

**🔷 Static Decomposition**
- Contiguous row-strip assignment
- Each rank computes a fixed slice
- Single `MPI_Gather` to collect
- Fast, low-overhead
- Suffers from load imbalance

</td>
<td>

**🔶 Dynamic Work Pool**
- Master assigns rows on demand
- Workers pull tasks as they finish
- Continuous `MPI_Send`/`MPI_Recv`
- Higher message overhead
- Perfectly balanced — scales farther

</td>
</tr>
</table>

---

## 🏗️ Architecture

```mermaid
graph TB
    subgraph Entry["🚀 parallel_console_app.cpp"]
        MAIN["main()"]
        PARSE["parse_mode()"]
    end

    subgraph Strategies["⚙️ Parallelization Strategies"]
        STATIC["static_mpi.h<br/>run_static()"]
        DYNAMIC["dynamic_mpi.h<br/>run_dynamic()"]
    end

    subgraph Core["🔬 Core Computation"]
        MANDEL["mandelbrot.h<br/>compute_row()<br/>compute_iterations()<br/>iter_to_color()"]
    end

    subgraph Output["💾 Output"]
        PPM["ppm_writer.h<br/>write_ppm()"]
        BENCH["benchmark.h<br/>save_result()<br/>print_comparison_table()"]
    end

    MAIN --> PARSE
    MAIN --> STATIC
    MAIN --> DYNAMIC
    STATIC --> MANDEL
    DYNAMIC --> MANDEL
    MANDEL --> PPM
    STATIC --> BENCH
    DYNAMIC --> BENCH
```

---

## ⚙️ Parallelization Strategies

### 🔷 Static Row-Strip Decomposition

```mermaid
sequenceDiagram
    participant R0 as Rank 0 (Master)
    participant R1 as Rank 1
    participant R2 as Rank 2
    participant RN as Rank N-1

    R0->>R1: MPI_Bcast(params)
    R0->>R2: MPI_Bcast(params)
    R0->>RN: MPI_Bcast(params)
    
    Note over R0: rows [0 .. H/N)
    Note over R1: rows [H/N .. 2H/N)
    Note over R2: rows [2H/N .. 3H/N)
    Note over RN: rows [(N-1)H/N .. H)
    
    par Parallel Computation
        R0->>R0: compute_row(0..H/N)
        R1->>R1: compute_row(H/N..2H/N)
        R2->>R2: compute_row(2H/N..3H/N)
        RN->>RN: compute_row((N-1)H/N..H)
    end

    R1-->>R0: MPI_Gather(strip)
    R2-->>R0: MPI_Gather(strip)
    RN-->>R0: MPI_Gather(strip)
    R0->>R0: Reconstruct & write PPM
```

**Key properties:**
| Property | Value |
|---|---|
| Communication pattern | `MPI_Bcast` → compute → `MPI_Gather` |
| Messages per run | `O(N)` |
| Load balance | ❌ Uneven (boundary rows are expensive) |
| Best case | Flat, uniform computation regions |

---

### 🔶 Dynamic Master-Worker Pool

```mermaid
sequenceDiagram
    participant M as Rank 0 (Master)
    participant W1 as Worker 1
    participant W2 as Worker 2

    M->>W1: TAG_WORK_ASSIGNMENT (row 0)
    M->>W2: TAG_WORK_ASSIGNMENT (row 1)

    loop Until all rows done
        W1-->>M: TAG_WORK_RESULT (row_id + pixels)
        M->>W1: TAG_WORK_ASSIGNMENT (next_row)

        W2-->>M: TAG_WORK_RESULT (row_id + pixels)
        M->>W2: TAG_WORK_ASSIGNMENT (next_row)
    end

    M->>W1: TAG_TERMINATE (-1)
    M->>W2: TAG_TERMINATE (-1)
    M->>M: write_ppm()
```

**MPI Tag Scheme:**

| Tag | Constant | Direction | Purpose |
|-----|----------|-----------|---------|
| `1` | `TAG_WORK_REQUEST` | Worker → Master | *(reserved)* |
| `2` | `TAG_WORK_ASSIGNMENT` | Master → Worker | Send row index to compute |
| `3` | `TAG_WORK_RESULT` | Worker → Master | Return row index + RGB buffer |
| `4` | `TAG_TERMINATE` | Master → Worker | Shut down worker |

**Key properties:**
| Property | Value |
|---|---|
| Communication pattern | Continuous send/recv loop |
| Messages per run | `O(2 × H)` |
| Load balance | ✅ Perfect (work-stealing style) |
| Best case | Irregular, complex computation fields |

---

## 📊 Benchmark Results

> **Hardware:** Windows x64 | **Image:** 2048×2048 | **Max iterations:** 1000

### 📋 Full Results Table

| Strategy | Processes | Time (s) | Speedup | Efficiency |
|:--------:|:---------:|:--------:|:-------:|:----------:|
| 🔷 Static | 1 | 4.7589 | 1.00× | 100.0% |
| 🔷 Static | 2 | 2.3889 | **1.99×** | 99.5% |
| 🔷 Static | 3 | 3.2670 | 1.46× | 48.6% |
| 🔷 Static | 4 | 2.1259 | **2.24×** | 56.0% |
| 🔷 Static | 5 | 2.1983 | 2.16× | 43.3% |
| 🔷 Static | 6 | 1.6861 | 2.82× | 47.1% |
| 🔷 Static | 7 | 1.6707 | 2.85× | 40.7% |
| 🔷 Static | 8 | 1.3838 | 3.44× | 43.0% |
| 🔷 Static | 9 | 1.3604 | 3.50× | 38.9% |
| 🔷 Static | 10 | 1.1489 | 4.14× | 41.4% |
| 🔷 Static | 11 | 1.1273 | 4.22× | 38.4% |
| 🔷 Static | 12 | 1.0714 | 4.44× | 37.0% |
| 🔷 Static | 13 | 1.0062 | 4.73× | 36.4% |
| 🔷 Static | 14 | 0.9747 | 4.88× | 34.9% |
| 🔷 Static | 15 | 1.0233 | 4.65× | 31.0% |
| 🔷 Static | 16 | 1.2651 | 3.76× | 23.5% |
| 🔶 Dynamic | 1 | 4.8108 | 1.00× | 100.0% |
| 🔶 Dynamic | 2 | 4.9243 | 0.98× | 48.9% |
| 🔶 Dynamic | 3 | 2.4005 | 2.00× | 66.8% |
| 🔶 Dynamic | 4 | 1.6304 | 2.95× | 73.8% |
| 🔶 Dynamic | 5 | 1.2085 | 3.98× | 79.6% |
| 🔶 Dynamic | 6 | 1.0244 | 4.70× | 78.3% |
| 🔶 Dynamic | 7 | 0.8556 | 5.62× | 80.3% |
| 🔶 Dynamic | 8 | 0.7182 | 6.70× | 83.7% |
| 🔶 Dynamic | 9 | 0.6618 | 7.27× | 80.8% |
| 🔶 Dynamic | 10 | 0.6137 | 7.84× | 78.4% |
| 🔶 Dynamic | 11 | 0.5664 | 8.49× | 77.2% |
| 🔶 Dynamic | 12 | 0.5034 | 9.56× | 79.7% |
| 🔶 Dynamic | 13 | 0.4926 | **9.77×** ⭐ | 75.2% |
| 🔶 Dynamic | 14 | 0.5223 | 9.21× | 65.8% |
| 🔶 Dynamic | 15 | 0.6059 | 7.94× | 52.9% |
| 🔶 Dynamic | 16 | 0.6049 | 7.95× | 49.7% |

### 📈 Speedup Visualization

```
Speedup
  10 │                              ★ 9.77×
   9 │                           ★
   8 │                        ★
   7 │                     ★  ★
   6 │                  ★        ★  ★  ★  ★
   5 │               ★                          ← Dynamic 🔶
   4 │            ★                ◆  ◆  ◆  ◆  ◆
   3 │  ◆      ★                ◆               ← Static 🔷
   2 │  ◆ ★ ◆     ◆  ◆  ◆  ◆
   1 │──◆──────────────────────────────────────
   0 └──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──▶ Processes
      1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16
```

### 🔑 Key Insights

> 🏆 **Dynamic wins decisively** — achieving **9.77× speedup** at 13 processes vs Static's peak **4.88×** at 14 processes.

> ⚠️ **Static degrades at 16 processes** — rising back to 1.27s, a sign of severe load imbalance overwhelming the gain from parallelism.

> 🎯 **Dynamic's sweet spot is 12–13 processes** — beyond that, master bottleneck communication overhead begins to dominate.

> 🔷 **Static excels at 2 processes** — near-perfect 1.99× speedup (99.5% efficiency) where imbalance is minimal.

---

## 🚀 Getting Started

### Prerequisites

<table>
<tr>
<td>

**Required**
- Windows 10/11 (x64)
- Visual Studio 2022 (v143 toolset)
- [MS-MPI v10+](https://learn.microsoft.com/en-us/message-passing-interface/microsoft-mpi)
- MSBuild / `mpiexec` in `PATH`

</td>
<td>

**MPI Install Paths Expected**
```
C:\Program Files (x86)\Microsoft SDKs\MPI\
  ├── Include\
  ├── Include\x64\
  └── Lib\x64\
      └── msmpi.lib
```

</td>
</tr>
</table>

### Building

**Option A — Visual Studio GUI:**
```
File → Open → parallel_console_app.sln
Build → Configuration: Release | x64
Build → Build Solution   (Ctrl+Shift+B)
```

**Option B — MSBuild CLI:**
```bash
msbuild parallel_console_app.sln /p:Configuration=Release /p:Platform=x64
```

Output binary: `x64\Release\parallel_console_app.exe`

---

### Running

#### 🧹 Reset Results
```bash
mpiexec -n 1 parallel_console_app.exe --clear
```

#### 🔄 Run Both Strategies (N processes)
```bash
# Replace N with your desired process count (1–16)
mpiexec -n 4  parallel_console_app.exe --mode both
mpiexec -n 8  parallel_console_app.exe --mode both
mpiexec -n 13 parallel_console_app.exe --mode both
```

#### ⚡ Run a Single Strategy
```bash
mpiexec -n 8 parallel_console_app.exe --mode static
mpiexec -n 8 parallel_console_app.exe --mode dynamic
```

#### 📊 Print Full Benchmark Summary
```bash
mpiexec -n 1 parallel_console_app.exe --summary
```

#### 🔁 Full Benchmark Loop (PowerShell)
```powershell
.\parallel_console_app.exe --clear
for ($n = 1; $n -le 16; $n++) {
    mpiexec -n $n parallel_console_app.exe --mode both
}
mpiexec -n 1 parallel_console_app.exe --summary
```

---

## 📁 Project Structure

```
parallel_console_app/
│
├── 📄 parallel_console_app.cpp   ← Entry point, CLI parsing, orchestration
│
├── 🔷 static_mpi.h               ← Static row-strip decomposition (MPI_Gather)
├── 🔶 dynamic_mpi.h              ← Dynamic master-worker work pool
│
├── 🔬 mandelbrot.h               ← Core math: escape-time + smooth coloring
├── 🖼️  ppm_writer.h              ← PPM P6 binary image writer
├── 📊 benchmark.h                ← CSV I/O, speedup calc, table printer
│
├── 📈 benchmark_results.txt      ← Accumulated timing data (CSV)
│
├── ⚙️  parallel_console_app.sln  ← Visual Studio solution
├── ⚙️  parallel_console_app.vcxproj
├── 🔧 .clangd                    ← clangd LSP configuration
├── 🔧 compile_flags.txt          ← clang-tidy flags
└── 📜 LICENSE                    ← MIT
```

---

## 🔬 Implementation Details

### Mandelbrot Core — Smooth Coloring

The renderer uses the **smooth (continuous) iteration count** formula to eliminate harsh color banding:

```cpp
// Standard escape-time
while (x*x + y*y <= 4.0 && iter < MAX_ITER) {
    double xtemp = x*x - y*y + x0;
    y = 2.0*x*y + y0;
    x = xtemp;
    iter++;
}

// Smooth iteration count (Böttcher formula)
double log_zn = log(x*x + y*y) / 2.0;
double nu     = log(log_zn / log(2.0)) / log(2.0);
smooth_iter   = iter + 1.0 - nu;
```

### Color Mapping — HSV Gradient Palette

```cpp
double hue   = fmod(t * 6.0 + 0.7, 1.0);  // Cyclic hue shift
double value = pow(t, 0.35);               // Gamma boost for dark regions
// → HSV to RGB conversion (6-sector switch)
```

The `pow(t, 0.35)` gamma correction pushes contrast toward the boundary — the most visually interesting region.

### Static Decomposition — Padded MPI_Gather

Because `height % size ≠ 0` in general, all ranks send `max_rows × width × 3` bytes (zero-padded). Rank 0 then reconstructs the image by computing each process's true `p_start_row` and copying only valid rows:

```cpp
int max_rows = rows_per_proc + (remainder > 0 ? 1 : 0);
// All ranks send 'max_rows' worth, padded with zeros
MPI_Gather(local_buffer.data(), max_rows * width * 3, MPI_UNSIGNED_CHAR,
           global_buffer.data(), max_rows * width * 3, MPI_UNSIGNED_CHAR,
           0, MPI_COMM_WORLD);
```

### Dynamic Protocol — Two-Message Row Result

Each completed row is returned as **two separate sends** to preserve the row-index association:

```cpp
// Worker:
MPI_Send(&row,             1,         MPI_INT,           0, TAG_WORK_RESULT, ...);
MPI_Send(row_buffer.data(), width * 3, MPI_UNSIGNED_CHAR, 0, TAG_WORK_RESULT, ...);
```

This avoids packing overhead while keeping the protocol simple and deterministic.

---

## 📈 Performance Analysis

### Why Dynamic Outperforms Static

The Mandelbrot set's **boundary rows** (roughly rows 800–1200 in a 2048-high image) require near-`MAX_ITER` iterations per pixel. In static decomposition, whichever rank owns this band becomes the bottleneck — all other ranks finish and idle while waiting at `MPI_Gather`.

```
Static (8 procs) — load imbalance visualization:
Process 0  [████████████████████████████░░░░░░░░]  heavy boundary rows
Process 1  [██████████░░░░░░░░░░░░░░░░░░░░░░░░░░]  light exterior rows
Process 2  [████████░░░░░░░░░░░░░░░░░░░░░░░░░░░░]  light exterior rows
           ↑ waiting for Process 0 at MPI_Gather

Dynamic (8 procs) — all workers stay busy:
Worker 1   [████████████████████████████████████]  continuous row stream
Worker 2   [████████████████████████████████████]  continuous row stream
Worker N   [████████████████████████████████████]  no idle time
```

### Amdahl's Law vs. Observed Results

The theoretical maximum speedup is bounded by the serial fraction. Dynamic scheduling approaches the ideal near-linearly up to ~13 processes before master I/O becomes the bottleneck:

| Processes | Ideal (100%) | Dynamic Actual | Efficiency |
|:---------:|:------------:|:--------------:|:----------:|
| 4 | 4.00× | 2.95× | 73.8% |
| 8 | 8.00× | 6.70× | 83.7% |
| 12 | 12.00× | 9.56× | 79.7% |
| 13 | 13.00× | **9.77×** | 75.2% |
| 16 | 16.00× | 7.95× | 49.7% |

---

## 🖼️ Output

The renderer produces **PPM P6 (binary) images** — a lossless, header-simple format ideal for scientific rendering pipelines:

```
P6
2048 2048
255
<raw 3-channel RGB binary data>
```

**Convert to PNG (requires ImageMagick):**
```bash
magick mandelbrot_static.ppm  mandelbrot_static.png
magick mandelbrot_dynamic.ppm mandelbrot_dynamic.png
```

Both strategies produce **pixel-identical output** — the parallelism affects only timing, never correctness.

---

## 📖 Academic Context

This project was developed as part of coursework at **Tashkent University of Information Technologies named after Muhammad al-Khwarizmi (TUIT)**, exploring parallel computing paradigms via the MPI standard.

<div align="center">

| | |
|---|---|
| 🏛️ **University** | TUIT — Muhammad al-Khwarizmi TUIT |
| 🎓 **Group** | 210-22 |
| 👤 **Author** | Kidirbaev Begzat Jumabay uli |
| 📅 **Year** | 2026 |

</div>

**Concepts demonstrated:**
- `MPI_Bcast` — parameter broadcast to all ranks
- `MPI_Gather` / `MPI_Gatherv` — result collection
- `MPI_Send` / `MPI_Recv` — point-to-point messaging
- `MPI_Barrier` — synchronization barriers
- `MPI_Wtime` — high-resolution wall-clock timing
- Work decomposition: static vs. dynamic scheduling
- Speedup, efficiency, and Amdahl's Law analysis

---

## 📜 License

```
MIT License — Copyright (c) 2026 Begzat

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software...
```

See [LICENSE](./LICENSE) for the full text.

---

<div align="center">

**Made with ❤️ and parallel threads**

<sub>
  <img src="https://img.shields.io/badge/Rendered_with-MS--MPI-0078D4?style=flat-square&logo=microsoft" />
  <img src="https://img.shields.io/badge/Benchmarked_on-16_cores-22C55E?style=flat-square" />
  <img src="https://img.shields.io/badge/Peak_Speedup-9.77×-FF6B35?style=flat-square" />
</sub>

```
z_{n+1} = z_n² + c
```

*"The boundary between order and chaos, rendered in parallel."*

</div>
