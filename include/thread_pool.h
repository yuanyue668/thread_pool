#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "safe_queue.h"

/**
 * @brief Thread pool implementation for executing tasks asynchronously
 * 
 * This class provides a thread pool that manages a fixed number of worker threads.
 * Tasks can be submitted to the pool and will be executed by one of the worker threads.
 * The pool supports functions with any signature and returns a std::future for result retrieval.
 * 
 * Thread-safe: All public methods are thread-safe and can be called from multiple threads.
 */
class ThreadPool {
private:
  /**
   * @brief Worker thread class that processes tasks from the queue
   */
  class ThreadWorker {
  private:
    size_t m_id;
    ThreadPool* m_pool;

  public:
    /**
     * @brief Construct a thread worker
     * @param pool Pointer to the thread pool
     * @param id Worker thread ID
     */
    ThreadWorker(ThreadPool* pool, size_t id)
      : m_pool(pool), m_id(id) {
    }

    /**
     * @brief Main worker loop - continuously processes tasks from the queue
     */
    void operator()() {
      std::function<void()> task;

      while (true) {
        {
          std::unique_lock<std::mutex> lock(m_pool->m_condition_mutex);

          // Wait until there's a task or shutdown is requested
          // Using predicate to avoid spurious wakeups
          m_pool->m_condition_variable.wait(lock, [this] {
            return !m_pool->m_queue.empty() || m_pool->m_shutdown.load();
          });

          // If shutdown is requested and queue is empty, exit
          if (m_pool->m_shutdown.load() && m_pool->m_queue.empty()) {
            return;
          }

          // Try to dequeue a task
          if (!m_pool->m_queue.dequeue(task)) {
            continue; // Queue was empty (shouldn't happen with proper predicate)
          }
        }

        // Execute the task outside the lock to allow other threads to work concurrently
        // Exceptions are captured by packaged_task and propagated via std::future
        task();
      }
    }
  };

  std::atomic<bool> m_shutdown;
  SafeQueue<std::function<void()>> m_queue;
  std::vector<std::thread> m_threads;
  std::mutex m_condition_mutex;
  std::condition_variable m_condition_variable;
  bool m_initialized;
  size_t m_num_threads;

public:
  /**
   * @brief Construct a thread pool
   * @param num_threads Number of worker threads to create
   * @throws std::invalid_argument if num_threads is 0
   */
  explicit ThreadPool(size_t num_threads)
    : m_shutdown(false), m_initialized(false), m_num_threads(num_threads) {
    if (num_threads == 0) {
      throw std::invalid_argument("ThreadPool: number of threads must be greater than 0");
    }
    m_threads.reserve(num_threads);
  }

  /**
   * @brief Deleted copy constructor
   */
  ThreadPool(const ThreadPool&) = delete;

  /**
   * @brief Deleted move constructor
   */
  ThreadPool(ThreadPool&&) = delete;

  /**
   * @brief Deleted copy assignment operator
   */
  ThreadPool& operator=(const ThreadPool&) = delete;

  /**
   * @brief Deleted move assignment operator
   */
  ThreadPool& operator=(ThreadPool&&) = delete;

  /**
   * @brief Destructor - automatically shuts down the pool if not already done
   */
  ~ThreadPool() {
    if (m_initialized && !m_shutdown.load()) {
      shutdown();
    }
  }

  /**
   * @brief Initialize the thread pool and start worker threads
   * @throws std::runtime_error if pool is already initialized
   */
  void init() {
    if (m_initialized) {
      throw std::runtime_error("ThreadPool: already initialized");
    }

    for (size_t i = 0; i < m_num_threads; ++i) {
      m_threads.emplace_back(ThreadWorker(this, i));
    }

    m_initialized = true;
  }

  /**
   * @brief Shutdown the thread pool
   * 
   * Signals all worker threads to stop and waits for them to finish.
   * Any tasks remaining in the queue will be processed before threads exit.
   * This method is thread-safe and can be called multiple times safely.
   */
  void shutdown() {
    if (m_shutdown.load()) {
      return; // Already shutting down or shut down
    }

    m_shutdown.store(true);
    m_condition_variable.notify_all();

    for (auto& thread : m_threads) {
      if (thread.joinable()) {
        thread.join();
      }
    }
  }

  /**
   * @brief Submit a function to be executed asynchronously by the pool
   * 
   * @tparam F Function type
   * @tparam Args Argument types
   * @param f Function to execute
   * @param args Arguments to pass to the function
   * @return std::future containing the result of the function execution
   * @throws std::runtime_error if pool is not initialized or is shutting down
   */
  template<typename F, typename... Args>
  auto submit(F&& f, Args&&... args) -> std::future<decltype(f(args...))> {
    if (!m_initialized) {
      throw std::runtime_error("ThreadPool: must call init() before submitting tasks");
    }

    if (m_shutdown.load()) {
      throw std::runtime_error("ThreadPool: cannot submit tasks after shutdown");
    }

    // Create a packaged_task to capture the function and its result
    using ReturnType = decltype(f(args...));
    auto task_ptr = std::make_shared<std::packaged_task<ReturnType()>>(
      std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    // Wrap packaged task into void function for queue storage
    std::function<void()> wrapper_func = [task_ptr]() {
      (*task_ptr)();
    };

    // Enqueue the wrapper function and notify waiting threads atomically
    // This ensures proper synchronization in high-concurrency scenarios
    {
      std::lock_guard<std::mutex> lock(m_condition_mutex);
      m_queue.enqueue(std::move(wrapper_func));
      m_condition_variable.notify_one();
    }

    // Return future from packaged_task
    return task_ptr->get_future();
  }

  /**
   * @brief Get the number of worker threads
   * @return Number of threads in the pool
   */
  size_t size() const {
    return m_threads.size();
  }

  /**
   * @brief Check if the pool is initialized
   * @return true if initialized, false otherwise
   */
  bool is_initialized() const {
    return m_initialized;
  }

  /**
   * @brief Check if the pool is shutting down or has shut down
   * @return true if shutting down or shut down, false otherwise
   */
  bool is_shutdown() const {
    return m_shutdown.load();
  }
};
