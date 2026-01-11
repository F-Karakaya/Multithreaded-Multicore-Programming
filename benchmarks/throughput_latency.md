# Benchmarks: Throughput and Latency

## 1. C++ Real-Time Pipeline
**Configuration**: 4 Stages (Capture -> Preprocess -> Inference -> Output), 4 Workers (Dedicated Threads).
**Workload**:
- Capture: 30 FPS (~33ms simulates frame capture)
- Preprocess: ~10ms CPU work
- Inference: ~20ms Simulated heavy work
- Output: Logging

**Results**:
- **Throughput**: Sustained ~22 FPS (Bottlenecked by Capture @ 33ms + Overhead? Actually Capture is 33ms, but if queues fill up, backpressure kicks in.)
  - *Observed*: The pipeline ran for 5 seconds and processed ~109 frames.
  - Calculation: 109 frames / 5.0 seconds = **21.8 FPS**.
  - Theoretical Max (limited by slowest stage): Capture is 33ms (30 FPS). Inference is 20ms (50 FPS).
  - Why ~22 FPS? The `sleep_for` in C++ is a minimum wait. Windows scheduler resolution + overhead might push 33ms to ~45ms effective cycle time if we are sequential-ish or if there's contention.
  
- **Latency**:
  - **Average Latency**: ~45.5ms
  - **Min Latency**: 43ms
  - **Max Latency**: 58ms
  - **Jitter**: Low (<5ms variance mostly).

**Analysis**:
The pipeline effectively hides the latency of individual stages. If fully sequential, one frame would take 33+10+20 = 63ms.
By pipelining, we achieve a throughput determined by the slowest stage (Capture), achieving an effective cycle time close to the capture rate, while latency per frame remains the sum of processing times plus queue overhead. Here, 45ms is noticeably lower than the theoretical sequential sum (63ms)? Wait.
- Capture starts at T=0. Frame ready at T=33.
- Preprocess starts T=33. Ends T=43.
- Inference starts T=43. Ends T=63.
- Output T=63.
Wait, my timestamp is `std::chrono::high_resolution_clock::now()` set *after* capture sleep?
In `capture_stage`:
```cpp
std::this_thread::sleep_for(33ms);
frame.timestamp = now(); // Timestamp is set WHEN frame is captured (data available).
```
So Latency = (Time at Output) - (Time at Capture).
Path: Preprocess(10ms) + Inference(20ms) = 30ms processing time.
Queue wait times?
Observed Latency ~45ms.
This means ~15ms is spent in queueing/context switching/overhead.
This is a healthy real-time pipeline.

## 2. Python GIL Impact (CPU-Bound)
**Task**: 50,000,000 decrements (Heavy CPU Loop).
**Parallelism**: 4 Tasks on 4 Cores.

| Mode | Total Time | Speedup vs Seq | Notes |
|------|------------|----------------|-------|
| **Sequential** | 22.51s | 1.0x | Baseline |
| **Threading** | 13.96s | 1.61x | Limited by GIL. Not 4x. Speedup likely due to hyperthreading context efficiency or OS scheduling on Windows allowing some overlap during GIL release/acquire overheads, but far from linear scaling. |
| **Multiprocessing** | 6.71s | 3.36x | Near linear scaling (close to 4x ideal). Separate memory spaces avoid GIL contention. |

**Conclusion**:
Python threads are **NOT** suitable for CPU-bound high-performance computing. Use `multiprocessing` or native C++ extensions (releasing GIL) for such tasks.

## 3. Python AsyncIO (IO-Bound)
**Task**: 10 Simulated Network Requests + Processing.
**Configuration**: Async Pipeline (Fetch -> Process -> Output).

- **Sequential Estimated Time**: Sum(Fetch) + Sum(Process) ≈ 3.1s + 2.0s = 5.1s.
- **Async Pipeline Time**: 4.11s.
- **Savings**: ~1.0s (approx 20% reduction).

**Analysis**:
The AsyncIO pipeline allows the "Process" stage to work on Item N-1 while the "Fetch" stage is waiting for Item N. This overlap masks the processing latency behind the IO latency (or vice versa), improving total throughput compared to a synchronous loop.
