#pragma once

#include <mutex>
#include <queue>

/**
 * @brief Thread-safe queue implementation using std::queue with mutex protection
 * 
 * This class provides a thread-safe wrapper around std::queue, ensuring
 * that all operations (enqueue, dequeue, empty, size) are atomic and safe
 * for concurrent access from multiple threads.
 * 
 * @tparam T The type of elements stored in the queue
 */
template <typename T>
class SafeQueue {
private:
  std::queue<T> m_queue;
  mutable std::mutex m_mutex;

public:
  /**
   * @brief Default constructor
   */
  SafeQueue() = default;

  /**
   * @brief Deleted copy constructor (thread-safe queues should not be copied)
   */
  SafeQueue(const SafeQueue& other) = delete;

  /**
   * @brief Deleted move constructor
   */
  SafeQueue(SafeQueue&& other) = delete;

  /**
   * @brief Destructor
   */
  ~SafeQueue() = default;

  /**
   * @brief Deleted copy assignment operator
   */
  SafeQueue& operator=(const SafeQueue& other) = delete;

  /**
   * @brief Deleted move assignment operator
   */
  SafeQueue& operator=(SafeQueue&& other) = delete;

  /**
   * @brief Check if the queue is empty
   * @return true if the queue is empty, false otherwise
   */
  bool empty() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_queue.empty();
  }

  /**
   * @brief Get the number of elements in the queue
   * @return The size of the queue
   */
  size_t size() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_queue.size();
  }

  /**
   * @brief Enqueue an element by lvalue reference
   * @param t The element to enqueue
   */
  void enqueue(const T& t) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_queue.push(t);
  }

  /**
   * @brief Enqueue an element by rvalue reference (move semantics)
   * @param t The element to enqueue (will be moved)
   */
  void enqueue(T&& t) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_queue.push(std::move(t));
  }

  /**
   * @brief Dequeue an element from the queue
   * @param t Reference to store the dequeued element
   * @return true if an element was dequeued, false if the queue was empty
   */
  bool dequeue(T& t) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_queue.empty()) {
      return false;
    }

    t = std::move(m_queue.front());
    m_queue.pop();
    return true;
  }
};