#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <thread>


#include "../thread_pool/thread_pool.h"

// --- Thread-Safe Bounded Queue ---
template <typename T> class BoundedQueue {
public:
  explicit BoundedQueue(size_t capacity)
      : capacity_(capacity), stopped_(false) {}

  void push(T item) {
    std::unique_lock<std::mutex> lock(mutex_);
    // Wait while full
    not_full_.wait(lock,
                   [this]() { return queue_.size() < capacity_ || stopped_; });

    if (stopped_)
      return;

    queue_.push(std::move(item));
    not_empty_.notify_one();
  }

  bool pop(T &item) {
    std::unique_lock<std::mutex> lock(mutex_);
    // Wait while empty
    not_empty_.wait(lock, [this]() { return !queue_.empty() || stopped_; });

    if (queue_.empty() && stopped_)
      return false;

    item = std::move(queue_.front());
    queue_.pop();
    not_full_.notify_one();
    return true;
  }

  void stop() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      stopped_ = true;
    }
    not_empty_.notify_all();
    not_full_.notify_all();
  }

private:
  std::queue<T> queue_;
  size_t capacity_;
  std::atomic<bool> stopped_;
  std::mutex mutex_;
  std::condition_variable not_full_;
  std::condition_variable not_empty_;
};

// --- Data Structures ---
struct Frame {
  int id;
  std::vector<uint8_t> data; // Simulate image data
  std::chrono::high_resolution_clock::time_point timestamp;
  std::string metadata;
};

// --- Pipeline Stages ---

void capture_stage(BoundedQueue<Frame> &output_queue,
                   std::atomic<bool> &running) {
  int frame_id = 0;
  while (running) {
    // Simulate grabbing a frame from a camera (e.g., 30 FPS -> ~33ms)
    std::this_thread::sleep_for(std::chrono::milliseconds(33));

    Frame frame;
    frame.id = ++frame_id;
    frame.data.resize(1024 * 768 * 3, 0); // 1080p-ish buffer simulation
    frame.timestamp = std::chrono::high_resolution_clock::now();

    output_queue.push(std::move(frame));

    // Backpressure visualization: if we blocked on push, this loop slows down
  }
  output_queue.stop();
}

void preprocess_stage(BoundedQueue<Frame> &input_queue,
                      BoundedQueue<Frame> &output_queue) {
  Frame frame;
  while (input_queue.pop(frame)) {
    // Simulate resizing / normalization (CPU work)
    // Assume it takes ~10ms
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    frame.metadata += " [Preprocessed]";

    output_queue.push(std::move(frame));
  }
  output_queue.stop();
}

void inference_stage(BoundedQueue<Frame> &input_queue,
                     BoundedQueue<Frame> &output_queue) {
  Frame frame;
  // We could use a ThreadPool here if we wanted parallel inference on multiple
  // frames For this pipeline, we'll simulate a heavy sequential inference
  // engine (e.g., GPU bound but driven by CPU)
  while (input_queue.pop(frame)) {
    // Simulate heavy inference ~20ms
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    frame.metadata += " [Inference]";

    output_queue.push(std::move(frame));
  }
  output_queue.stop();
}

void output_stage(BoundedQueue<Frame> &input_queue) {
  Frame frame;
  while (input_queue.pop(frame)) {
    auto now = std::chrono::high_resolution_clock::now();
    auto latency = std::chrono::duration_cast<std::chrono::milliseconds>(
                       now - frame.timestamp)
                       .count();

    std::cout << "[Output] Frame ID: " << frame.id << " | Latency: " << latency
              << "ms"
              << " | Path: " << frame.metadata << std::endl;
  }
}

int main() {
  std::cout << "Starting Real-Time Pipeline Simulation..." << std::endl;
  std::cout << "Architecture: Capture -> Preprocess -> Inference -> Output"
            << std::endl;

  // Queues with backpressure (capacity 5)
  BoundedQueue<Frame> q_capture_to_preprocess(5);
  BoundedQueue<Frame> q_preprocess_to_inference(5);
  BoundedQueue<Frame> q_inference_to_output(5);

  std::atomic<bool> running(true);

  // Launch pipeline threads
  std::thread t_capture(capture_stage, std::ref(q_capture_to_preprocess),
                        std::ref(running));
  std::thread t_preprocess(preprocess_stage, std::ref(q_capture_to_preprocess),
                           std::ref(q_preprocess_to_inference));
  std::thread t_inference(inference_stage, std::ref(q_preprocess_to_inference),
                          std::ref(q_inference_to_output));
  std::thread t_output(output_stage, std::ref(q_inference_to_output));

  // Run for 5 seconds
  std::this_thread::sleep_for(std::chrono::seconds(5));

  std::cout << "Stopping pipeline..." << std::endl;
  running = false; // Stop source

  // Join threads
  // Note: each stage stops the next queue when it finishes, so the changes
  // propagate.
  if (t_capture.joinable())
    t_capture.join();
  if (t_preprocess.joinable())
    t_preprocess.join();
  if (t_inference.joinable())
    t_inference.join();
  if (t_output.joinable())
    t_output.join();

  std::cout << "Pipeline finished." << std::endl;
  return 0;
}
