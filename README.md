# Multithreaded & Multicore Programming Showcase

## Overview
This repository serves as a comprehensive demonstration of high-performance concurrency patterns, real-time system design, and Programming Language-specific parallel computing constraints. It is designed to exhibit deep understanding of:
- **Thread Safety & Synchronization** (Mutexes, Condition Variables, Atomics)
- **Parallel Patterns** (Thread Pools, Pipelines, Producer-Consumer)
- **Python Code Execution** (GIL limitations, Multiprocessing, AsyncIO)
- **Performance Engineering** (Latency vs Throughput, Zero-Cost Abstractions)

## Repository Structure

- `cpp/thread_pool/`: **Fixed-Size Thread Pool**. A robust implementation re-using threads to amortize creation costs. Supports clean shutdown and exception safety.
- `cpp/pipelines/`: **Real-Time Data Pipeline**. A 4-stage pipeline (Capture -> Preprocess -> Inference -> Output) using bounded queues to manage backpressure and latency.
- `python/gil_examples/`: **GIL Analysis**. A comparative script demonstrating why Python threads fail for CPU-bound tasks vs Multiprocessing.
- `python/async/`: **AsyncIO Pipeline**. Demonstrates event-loop based concurrency for IO-bound workloads, showing how to overlap wait times without threads.
- `benchmarks/`: **Performance Reports**. Detailed throughput and latency measurements from the implementations.
- `profiling/`: **Profiling Notes**. Analysis of lock contention, memory access patterns, and design trade-offs.

## Key Technical Concepts

### Threads vs Processes
- **Threads** share the same memory space and are lightweight. Ideal for shared-state tasks but require careful synchronization (Mutex/Atomics) to avoid Race Conditions.
- **Processes** have independent memory spaces. Heavier to spawn but provide isolation and true parallelism in Python (bypassing GIL).

### The Python Global Interpreter Lock (GIL)
The GIL is a mutex that protects access to Python objects, preventing multiple threads from executing Python bytecodes at once.
- **CPU-Bound**: Threads contend for the GIL, resulting in performance degradation or minimal speedup. **Solution**: Use `multiprocessing`.
- **IO-Bound**: The GIL is released during blocking I/O calls (e.g., network/disk), making `threading` or `asyncio` highly effective.

### Real-Time Latency & Backpressure
In the `cpp/pipelines` example, we use **Bounded Queues**.
- If the Consumer is slow, the Producer is blocked (Backpressure).
- This prevents the queue from growing infinitely, which would increase latency (processing old data) and consume all memory.
- **Trade-off**: We sacrifice peak throughput stability to guarantee bounded latency for real-time responsiveness.

## Build & Run

### Prerequisites
- CMake 
- C++17 Compiler (MSVC, GCC, Clang)
- Python 3.10+

### 1. Build C++ Core
```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

### 2. Run Pipeline
```bash
./Release/realtime_pipeline.exe
```

### 3. Run Python Examples
```bash
# Compare Threading vs Multiprocessing
python python/gil_examples/threading_vs_multiprocessing.py

# Run AsyncIO Pipeline
python python/async/asyncio_pipeline.py
```

## Results Summary
See `benchmarks/throughput_latency.md` for full details.
- **C++ Pipeline**: ~22 FPS sustained, 45ms Latency (Zero-Copy).
- **Python CPU Scaling**: Multiprocessing 3.36x speedup (4 cores) vs Threading 1.61x.
- **AsyncIO**: Successfully hides IO latency by overlapping tasks.


## 👤 Author

**Furkan Karakaya**  
AI & Computer Vision Engineer  

📧 se.furkankarakaya@gmail.com  

⭐ If this project helps your workflow or research, consider starring the repository.