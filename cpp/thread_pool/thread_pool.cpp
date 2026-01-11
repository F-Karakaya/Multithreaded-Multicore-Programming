#include "thread_pool.h"
#include <iostream>

ThreadPool::ThreadPool(size_t num_threads) : stop(false) {
  if (num_threads == 0) {
    num_threads = 1; // Fallback
  }

  // Pre-allocate workers
  workers.reserve(num_threads);

  for (size_t i = 0; i < num_threads; ++i) {
    workers.emplace_back([this] {
      while (true) {
        std::function<void()> task;

        {
          // Lock the queue to check for tasks
          std::unique_lock<std::mutex> lock(this->queue_mutex);

          // Wait until there is a task or the pool is stopped
          this->condition.wait(
              lock, [this] { return this->stop || !this->tasks.empty(); });

          // If stopped and no tasks remain, exit the thread
          if (this->stop && this->tasks.empty()) {
            return;
          }

          // Get the task
          task = std::move(this->tasks.front());
          this->tasks.pop();
        }

        // Execute the task outside the lock!
        // This is crucial for parallelism. If we held the lock, only one thread
        // could work at a time.
        try {
          task();
        } catch (const std::exception &e) {
          // In a production system, we might log this to a file or monitoring
          // system. For now, we just print to stderr to avoid crashing the
          // worker thread.
          std::cerr << "[ThreadPool] Exception in worker thread: " << e.what()
                    << std::endl;
        } catch (...) {
          std::cerr << "[ThreadPool] Unknown exception in worker thread."
                    << std::endl;
        }
      }
    });
  }
}

ThreadPool::~ThreadPool() {
  {
    std::unique_lock<std::mutex> lock(queue_mutex);
    stop = true;
  }

  // Wake up all threads so they can check the stop flag and exit
  condition.notify_all();

  for (std::thread &worker : workers) {
    if (worker.joinable()) {
      worker.join();
    }
  }
}
