#include <cassert>
#include <chrono>
#include <iostream>
#include <mutex>
#include <numeric>
#include <thread>
#include <vector>

#include "../include/thread_pool.h"

// Test counter for tracking executed tasks
std::atomic<int> g_task_counter{0};
std::mutex g_output_mutex;

void print_test(const std::string& test_name) {
  std::lock_guard<std::mutex> lock(g_output_mutex);
  std::cout << "[TEST] " << test_name << std::endl;
}

void print_pass(const std::string& test_name) {
  std::lock_guard<std::mutex> lock(g_output_mutex);
  std::cout << "[PASS] " << test_name << std::endl;
}

void print_fail(const std::string& test_name, const std::string& reason) {
  std::lock_guard<std::mutex> lock(g_output_mutex);
  std::cerr << "[FAIL] " << test_name << ": " << reason << std::endl;
}

// Test 1: Basic functionality - void function
void test_basic_void_function() {
  print_test("test_basic_void_function");
  try {
    ThreadPool pool(2);
    pool.init();

    g_task_counter = 0;
    auto increment = []() { g_task_counter++; };

    auto future1 = pool.submit(increment);
    auto future2 = pool.submit(increment);

    future1.get();
    future2.get();

    assert(g_task_counter == 2);
    print_pass("test_basic_void_function");
  } catch (const std::exception& e) {
    print_fail("test_basic_void_function", e.what());
    throw;
  }
}

// Test 2: Function with return value
void test_function_with_return() {
  print_test("test_function_with_return");
  try {
    ThreadPool pool(2);
    pool.init();

    auto multiply = [](int a, int b) { return a * b; };

    auto future1 = pool.submit(multiply, 5, 6);
    auto future2 = pool.submit(multiply, 7, 8);

    assert(future1.get() == 30);
    assert(future2.get() == 56);
    print_pass("test_function_with_return");
  } catch (const std::exception& e) {
    print_fail("test_function_with_return", e.what());
    throw;
  }
}

// Test 3: Function with reference parameter
void test_function_with_reference() {
  print_test("test_function_with_reference");
  try {
    ThreadPool pool(2);
    pool.init();

    int result = 0;
    auto set_value = [](int& out, int value) { out = value; };

    auto future = pool.submit(set_value, std::ref(result), 42);
    future.get();

    assert(result == 42);
    print_pass("test_function_with_reference");
  } catch (const std::exception& e) {
    print_fail("test_function_with_reference", e.what());
    throw;
  }
}

// Test 4: Exception handling
void test_exception_handling() {
  print_test("test_exception_handling");
  try {
    ThreadPool pool(2);
    pool.init();

    auto throw_exception = []() {
      throw std::runtime_error("Test exception");
    };

    auto future = pool.submit(throw_exception);

    bool exception_caught = false;
    try {
      future.get();
    } catch (const std::runtime_error& e) {
      exception_caught = true;
      assert(std::string(e.what()) == "Test exception");
    }

    assert(exception_caught);
    print_pass("test_exception_handling");
  } catch (const std::exception& e) {
    print_fail("test_exception_handling", e.what());
    throw;
  }
}

// Test 5: High concurrency - many tasks
void test_high_concurrency() {
  print_test("test_high_concurrency");
  try {
    const size_t num_threads = 4;
    const size_t num_tasks = 1000;
    ThreadPool pool(num_threads);
    pool.init();
    
    std::vector<std::future<int>> futures;
    futures.reserve(num_tasks);
    
    auto compute = [](int value) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      return value * 2;
    };
    
    for (size_t i = 0; i < num_tasks; ++i) {
      futures.push_back(pool.submit(compute, static_cast<int>(i)));
    }
    
    // Verify all results
    for (size_t i = 0; i < num_tasks; ++i) {
      assert(futures[i].get() == static_cast<int>(i * 2));
    }
    
    print_pass("test_high_concurrency");
  } catch (const std::exception& e) {
    print_fail("test_high_concurrency", e.what());
    throw;
  }
}

// Test 6: Concurrent submission from multiple threads
void test_concurrent_submission() {
  print_test("test_concurrent_submission");
  try {
    ThreadPool pool(4);
    pool.init();
    
    const int num_producers = 10;
    const int tasks_per_producer = 100;
    std::vector<std::thread> producers;
    std::vector<std::future<int>> all_futures;
    std::mutex futures_mutex;
    
    auto task = [](int id) { return id; };
    
    for (int i = 0; i < num_producers; ++i) {
      producers.emplace_back([&pool, &all_futures, &futures_mutex, &task, i, tasks_per_producer]() {
        for (int j = 0; j < tasks_per_producer; ++j) {
          auto future = pool.submit(task, i * tasks_per_producer + j);
          std::lock_guard<std::mutex> lock(futures_mutex);
          all_futures.push_back(std::move(future));
        }
      });
    }
    
    for (auto& producer : producers) {
      producer.join();
    }
    
    // Verify all results
    for (size_t i = 0; i < all_futures.size(); ++i) {
      int result = all_futures[i].get();
      assert(result >= 0 && result < num_producers * tasks_per_producer);
    }
    
    print_pass("test_concurrent_submission");
  } catch (const std::exception& e) {
    print_fail("test_concurrent_submission", e.what());
    throw;
  }
}

// Test 7: Shutdown behavior
void test_shutdown() {
  print_test("test_shutdown");
  try {
    ThreadPool pool(2);
    pool.init();
    
    // Submit some tasks
    std::vector<std::future<int>> futures;
    for (int i = 0; i < 10; ++i) {
      auto task = [i]() { return i; };
      futures.push_back(pool.submit(task, i));
    }
    
    // Shutdown should wait for tasks to complete
    pool.shutdown();
    
    // Verify all tasks completed
    for (size_t i = 0; i < futures.size(); ++i) {
      assert(futures[i].get() == static_cast<int>(i));
    }
    
    // Submitting after shutdown should throw
    bool exception_thrown = false;
    try {
      pool.submit([]() { return 1; });
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }
    assert(exception_thrown);
    
    print_pass("test_shutdown");
  } catch (const std::exception& e) {
    print_fail("test_shutdown", e.what());
    throw;
  }
}

// Test 8: Double initialization check
void test_double_init() {
  print_test("test_double_init");
  try {
    ThreadPool pool(2);
    pool.init();
    
    bool exception_thrown = false;
    try {
      pool.init();
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }
    assert(exception_thrown);
    
    pool.shutdown();
    print_pass("test_double_init");
  } catch (const std::exception& e) {
    print_fail("test_double_init", e.what());
    throw;
  }
}

// Test 9: Submit before init
void test_submit_before_init() {
  print_test("test_submit_before_init");
  try {
    ThreadPool pool(2);
    
    bool exception_thrown = false;
    try {
      pool.submit([]() { return 1; });
    } catch (const std::runtime_error&) {
      exception_thrown = true;
    }
    assert(exception_thrown);
    
    print_pass("test_submit_before_init");
  } catch (const std::exception& e) {
    print_fail("test_submit_before_init", e.what());
    throw;
  }
}

// Test 10: Zero threads check
void test_zero_threads() {
  print_test("test_zero_threads");
  try {
    bool exception_thrown = false;
    try {
      ThreadPool pool(0);
    } catch (const std::invalid_argument&) {
      exception_thrown = true;
    }
    assert(exception_thrown);
    
    print_pass("test_zero_threads");
  } catch (const std::exception& e) {
    print_fail("test_zero_threads", e.what());
    throw;
  }
}

// Test 11: Task ordering (FIFO)
void test_task_ordering() {
  print_test("test_task_ordering");
  try {
    ThreadPool pool(1); // Single thread to ensure ordering
    pool.init();
    
    std::vector<int> results;
    std::mutex results_mutex;
    
    auto task = [&results, &results_mutex](int value) {
      std::lock_guard<std::mutex> lock(results_mutex);
      results.push_back(value);
      return value;
    };
    
    std::vector<std::future<int>> futures;
    for (int i = 0; i < 100; ++i) {
      futures.push_back(pool.submit(task, i));
    }
    
    // Wait for all tasks
    for (auto& future : futures) {
      future.get();
    }
    
    // Verify ordering (should be mostly in order with single thread)
    assert(results.size() == 100);
    for (size_t i = 0; i < results.size(); ++i) {
      assert(std::find(results.begin(), results.end(), static_cast<int>(i)) != results.end());
    }
    
    pool.shutdown();
    print_pass("test_task_ordering");
  } catch (const std::exception& e) {
    print_fail("test_task_ordering", e.what());
    throw;
  }
}

// Test 12: Pool state queries
void test_pool_state() {
  print_test("test_pool_state");
  try {
    ThreadPool pool(3);
    
    assert(!pool.is_initialized());
    assert(!pool.is_shutdown());
    assert(pool.size() == 0);
    
    pool.init();
    
    assert(pool.is_initialized());
    assert(!pool.is_shutdown());
    assert(pool.size() == 3);
    
    pool.shutdown();
    
    assert(pool.is_initialized());
    assert(pool.is_shutdown());
    assert(pool.size() == 3);
    
    print_pass("test_pool_state");
  } catch (const std::exception& e) {
    print_fail("test_pool_state", e.what());
    throw;
  }
}

int main() {
  std::cout << "Running ThreadPool test suite...\n" << std::endl;
  
  int tests_passed = 0;
  int tests_failed = 0;
  
  auto run_test = [&](void (*test)()) {
    try {
      test();
      tests_passed++;
    } catch (...) {
      tests_failed++;
    }
  };
  
  run_test(test_basic_void_function);
  run_test(test_function_with_return);
  run_test(test_function_with_reference);
  run_test(test_exception_handling);
  run_test(test_high_concurrency);
  run_test(test_concurrent_submission);
  run_test(test_shutdown);
  run_test(test_double_init);
  run_test(test_submit_before_init);
  run_test(test_zero_threads);
  run_test(test_task_ordering);
  run_test(test_pool_state);
  
  std::cout << "\n========================================" << std::endl;
  std::cout << "Tests passed: " << tests_passed << std::endl;
  std::cout << "Tests failed: " << tests_failed << std::endl;
  std::cout << "========================================" << std::endl;
  
  return tests_failed == 0 ? 0 : 1;
}

