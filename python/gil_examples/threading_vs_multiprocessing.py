import time
import threading
import multiprocessing
import os

# --- Calibration ---
# Adjust this number so that 'heavy_computation' takes roughly 0.5 - 1.0 second on a single core.
COMPUTATION_COUNT = 50_000_000

def heavy_computation(n):
    """
    Simulates a CPU-bound task.
    We just decrement a large number. This holds the GIL in Python
    because it's pure Python bytecode execution.
    """
    while n > 0:
        n -= 1

def run_sequential(iterations):
    print(f"\n[Sequential] Running {iterations} tasks sequentially...")
    start = time.time()
    for _ in range(iterations):
        heavy_computation(COMPUTATION_COUNT)
    end = time.time()
    return end - start

def run_threads(num_threads):
    print(f"\n[Threading] Running {num_threads} tasks with {num_threads} threads...")
    start = time.time()
    threads = []
    
    # Create threads
    for _ in range(num_threads):
        t = threading.Thread(target=heavy_computation, args=(COMPUTATION_COUNT,))
        threads.append(t)
        t.start()
    
    # Wait for all threads
    for t in threads:
        t.join()
        
    end = time.time()
    return end - start

def run_processes(num_processes):
    print(f"\n[Multiprocessing] Running {num_processes} tasks with {num_processes} processes...")
    start = time.time()
    processes = []
    
    # Create processes
    for _ in range(num_processes):
        p = multiprocessing.Process(target=heavy_computation, args=(COMPUTATION_COUNT,))
        processes.append(p)
        p.start()
        
    # Wait for all processes
    for p in processes:
        p.join()
        
    end = time.time()
    return end - start

if __name__ == "__main__":
    print(f"PID: {os.getpid()}")
    print("DEMONSTRATION: Python GIL Impact on CPU-bound workloads")
    print("-------------------------------------------------------")
    print("Explanation:")
    print("Python's Global Interpreter Lock (GIL) prevents multiple native threads "
          "from executing Python bytecodes at once. This means for CPU-bound tasks, "
          "multithreading often provides NO speedup (or is even slower due to context switching overhead).")
    print("Multiprocessing bypasses this by creating separate processes, each with its own memory space and GIL.\n")

    # Number of parallel tasks
    N = 4 

    # 1. Sequential
    seq_time = run_sequential(N)
    print(f"Sequential Time: {seq_time:.4f}s")
    
    # 2. Threading
    thread_time = run_threads(N)
    print(f"Threading Time:  {thread_time:.4f}s")
    
    # 3. Multiprocessing
    mp_time = run_processes(N)
    print(f"Multiprocessing Time: {mp_time:.4f}s")

    print("\n--- RESULTS ANALYSIS ---")
    print(f"Threading Speedup vs Sequential:    {seq_time / thread_time:.2f}x (Expected ~1.0x or worse)")
    print(f"Multiprocessing Speedup vs Sequential: {seq_time / mp_time:.2f}x (Expected ~{N}.0x on {N}+ cores)")
