#pragma once

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <future>
#include <type_traits>

/**
 * @brief A fixed-size thread pool implementation for high-performance concurrent task execution.
 * 
 * DESIGN CHOICES:
 * 1. Fixed-size Pool: Prevents the overhead of creating/destroying threads for every task.
 *    Thread creation is expensive (stack allocation, kernel scheduling), so we reuse threads.
 * 2. Shared Task Queue: Simple design for load balancing. All workers pull from the same queue.
 *    For extremely high throughput, per-thread queues with work stealing would be better to reduce
 *    lock contention, but a single mutex is sufficient for most general-purpose workloads.
 * 3. RAII & Clean Shutdown: The destructor ensures all threads are joined and the queue is processed
 *    (or stopped) before the pool is destroyed.
 */
class ThreadPool {
public:
    /**
     * @brief Construct a new Thread Pool object.
     * 
     * @param num_threads Number of worker threads to spawn. Defaults to hardware concurrency.
     */
    explicit ThreadPool(size_t num_threads = std::thread::hardware_concurrency());

    /**
     * @brief Destroy the Thread Pool object.
     * Waits for all threads to finish processing pending tasks.
     */
    ~ThreadPool();

    /**
     * @brief Enqueue a task for execution.
     * 
     * @tparam F Type of the callable.
     * @tparam Args types of arguments.
     * @param f Function to execute.
     * @param args Arguments to pass to the function.
     * @return std::future<typename std::result_of<F(Args...)>::type> Future result of the task.
     */
    template<class F, class... Args>
    auto enqueue(F&& f, Args&&... args) 
        -> std::future<typename std::invoke_result<F, Args...>::type>;

private:
    // Worker threads
    std::vector<std::thread> workers;

    // Task queue
    std::queue<std::function<void()>> tasks;

    // Synchronization primitives
    std::mutex queue_mutex;
    std::condition_variable condition;
    
    // Shutdown flag
    std::atomic<bool> stop;
};

// Template implementation must be in the header
template<class F, class... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args) 
    -> std::future<typename std::invoke_result<F, Args...>::type>
{
    using return_type = typename std::invoke_result<F, Args...>::type;

    // Package the task into a shared_ptr to a packaged_task.
    // This allows us to ignore the return type in the queue (handled by std::function<void()>)
    // while still returning a future to the caller.
    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );
        
    std::future<return_type> res = task->get_future();

    {
        std::unique_lock<std::mutex> lock(queue_mutex);

        // Don't allow enqueueing after stop
        if(stop) {
            throw std::runtime_error("enqueue on stopped ThreadPool");
        }

        tasks.emplace([task](){ (*task)(); });
    }

    condition.notify_one();
    return res;
}
