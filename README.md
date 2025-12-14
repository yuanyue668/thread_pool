# Thread Pool

A modern, thread-safe C++11 thread pool implementation designed for high-concurrency scenarios.

## Features

- ✅ **Thread-safe**: All operations are safe for concurrent access
- ✅ **High-performance**: Optimized for high-concurrency workloads
- ✅ **Exception-safe**: Exceptions are properly propagated via `std::future`
- ✅ **Flexible API**: Supports functions with any signature (void, return values, references)
- ✅ **Clean Code**: Well-documented, maintainable, and follows best practices
- ✅ **Comprehensive Tests**: Full test suite covering edge cases and concurrency scenarios

## Requirements

- C++11 or later
- CMake 3.5 or later
- A compiler with C++11 support (GCC 4.8+, Clang 3.3+, MSVC 2015+)

## Building

### Linux/macOS

```bash
mkdir build
cd build
cmake ..
make
```

### Windows (Visual Studio)

```bash
mkdir build
cd build
cmake .. -G "Visual Studio 15 2017 Win64"
# Then open the generated .sln file in Visual Studio
```

## Usage

### Basic Example

```cpp
#include "include/thread_pool.h"
#include <iostream>

int main() {
    // Create a thread pool with 4 worker threads
    ThreadPool pool(4);
    
    // Initialize the pool (start worker threads)
    pool.init();
    
    // Submit tasks
    auto future1 = pool.submit([]() {
        std::cout << "Task 1 executed" << std::endl;
    });
    
    auto future2 = pool.submit([](int a, int b) {
        return a + b;
    }, 5, 3);
    
    // Wait for results
    future1.get();
    int result = future2.get();
    std::cout << "Result: " << result << std::endl;
    
    // Shutdown the pool
    pool.shutdown();
    
    return 0;
}
```

### Function with Return Value

```cpp
ThreadPool pool(4);
pool.init();

auto multiply = [](int a, int b) { return a * b; };
auto future = pool.submit(multiply, 6, 7);

int result = future.get();  // result = 42
```

### Function with Reference Parameters

```cpp
ThreadPool pool(4);
pool.init();

int output = 0;
auto set_value = [](int& out, int value) { out = value; };
auto future = pool.submit(set_value, std::ref(output), 42);

future.get();
// output is now 42
```

### Exception Handling

```cpp
ThreadPool pool(4);
pool.init();

auto throw_error = []() {
    throw std::runtime_error("Something went wrong");
};

auto future = pool.submit(throw_error);

try {
    future.get();
} catch (const std::runtime_error& e) {
    std::cerr << "Caught exception: " << e.what() << std::endl;
}
```

### High-Concurrency Example

```cpp
ThreadPool pool(8);
pool.init();

std::vector<std::future<int>> futures;

// Submit 1000 tasks
for (int i = 0; i < 1000; ++i) {
    futures.push_back(pool.submit([](int x) {
        return x * 2;
    }, i));
}

// Collect results
for (auto& future : futures) {
    int result = future.get();
    // Process result...
}
```

## API Reference

### ThreadPool

#### Constructor

```cpp
explicit ThreadPool(size_t num_threads)
```

Creates a thread pool with the specified number of worker threads.

- **Parameters**: `num_threads` - Number of worker threads (must be > 0)
- **Throws**: `std::invalid_argument` if `num_threads` is 0

#### Methods

##### `void init()`

Initializes the thread pool and starts all worker threads.

- **Throws**: `std::runtime_error` if the pool is already initialized
- **Thread-safe**: Yes

##### `template<typename F, typename... Args> auto submit(F&& f, Args&&... args) -> std::future<decltype(f(args...))>`

Submits a function to be executed asynchronously by the thread pool.

- **Parameters**:
  - `f` - Function to execute (can be function pointer, lambda, functor, etc.)
  - `args...` - Arguments to pass to the function
- **Returns**: `std::future` containing the result of the function execution
- **Throws**: 
  - `std::runtime_error` if pool is not initialized
  - `std::runtime_error` if pool is shutting down or shut down
- **Thread-safe**: Yes

##### `void shutdown()`

Shuts down the thread pool. Signals all worker threads to stop and waits for them to finish. Any tasks remaining in the queue will be processed before threads exit.

- **Thread-safe**: Yes (can be called multiple times safely)

##### `size_t size() const`

Returns the number of worker threads in the pool.

##### `bool is_initialized() const`

Returns `true` if the pool has been initialized.

##### `bool is_shutdown() const`

Returns `true` if the pool is shutting down or has shut down.

## Thread Safety

All public methods of `ThreadPool` are thread-safe and can be called concurrently from multiple threads:

- Multiple threads can call `submit()` simultaneously
- `shutdown()` can be called from any thread
- State query methods (`size()`, `is_initialized()`, `is_shutdown()`) are safe to call concurrently

## Performance Considerations

1. **Thread Count**: Choose the number of threads based on your workload. Typically, `std::thread::hardware_concurrency()` is a good starting point.

2. **Task Granularity**: Avoid submitting very small tasks that complete in microseconds, as the overhead of task submission may exceed the task execution time.

3. **Exception Handling**: Exceptions thrown by tasks are captured and propagated via `std::future`. Always check futures for exceptions in production code.

4. **Shutdown**: Call `shutdown()` explicitly before destroying the pool to ensure all tasks complete gracefully.

## Running Tests

After building, run the test suite:

```bash
./build/test_thread_pool
```

The test suite includes:
- Basic functionality tests
- Exception handling tests
- High-concurrency stress tests
- Concurrent submission tests
- Shutdown behavior tests
- Edge case tests

## Code Quality

This implementation follows Clean Code principles:

- **Clear naming**: All identifiers have descriptive, meaningful names
- **Single responsibility**: Each class and method has a clear, focused purpose
- **Documentation**: Comprehensive comments and documentation
- **Error handling**: Proper exception handling and error messages
- **Thread safety**: All concurrency concerns are properly addressed

## High-Concurrency Optimizations

The implementation includes several optimizations for high-concurrency scenarios:

1. **Atomic operations**: Uses `std::atomic` for shutdown flag to avoid mutex contention
2. **Condition variables**: Efficient thread waiting instead of busy-waiting
3. **Lock scoping**: Minimizes lock hold time by releasing locks before task execution
4. **Synchronized enqueue/notify**: Ensures proper synchronization between task submission and thread wake-up

## Example Program

See `example/main.cpp` for a complete working example.

## License

See LICENSE file for details.

## Contributing

Contributions are welcome! Please ensure that:
- Code follows the existing style
- All tests pass
- New features include appropriate tests
- Documentation is updated

## References

- [C++ Concurrency in Action](https://www.manning.com/books/c-plus-plus-concurrency-in-action) by Anthony Williams
- [cppreference.com - Thread support library](https://en.cppreference.com/w/cpp/thread)
- [Thread Pool Pattern](https://en.wikipedia.org/wiki/Thread_pool)
