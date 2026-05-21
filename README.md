# async-logger

A thread-safe, asynchronous logger in C++17.

Logging calls return immediately — messages are queued internally and written to file and/or console by a dedicated background thread. Designed to be safe under high concurrency with zero blocking on the caller side.

## Features

- Non-blocking `log()` calls from any number of threads
- Background worker thread drains the queue asynchronously
- Configurable minimum log level (DEBUG / INFO / WARN / ERROR)
- Dual output: file + console (console togglable)
- Back-pressure: drops messages and counts them if the queue is full, rather than blocking callers
- Graceful shutdown — flushes all queued messages before destruction
- Millisecond-resolution timestamps
- Header-only public API — just include `logger.h`

## Design notes

The logger uses a `std::queue` protected by a `std::mutex` and a `std::condition_variable`. Producer threads (your application code) push messages onto the queue and signal the condition variable. The single worker thread wakes up, drains the queue, and writes to the output targets — releasing the lock during I/O so producers are never blocked by slow disk writes.

`std::atomic<bool>` is used for the `running_` flag and `dropped_` counter to avoid taking the mutex on the hot path.

## Build

```bash
cmake -B build
cmake --build build
./build/demo
```

Requires: CMake 3.14+, a C++17-capable compiler (g++ 7+ or clang++ 5+).

## Usage

```cpp
#include "logger.h"

asynclog::Logger::Config config;
config.filepath  = "app.log";
config.toConsole = true;
config.minLevel  = asynclog::Level::INFO;

asynclog::Logger logger(config);

logger.info("Application started");
logger.warn("Disk usage above 80%");
logger.error("Connection refused");

logger.flush(); // ensure all messages are written before exit
```

### Concurrent usage

```cpp
// Safe to call from any thread, any number of threads simultaneously
std::thread t1([&]{ logger.info("hello from thread 1"); });
std::thread t2([&]{ logger.warn("hello from thread 2"); });
t1.join(); t2.join();
```

## Log format

```
[2025-05-21 14:32:01.847] [INFO ] Application started
[2025-05-21 14:32:01.849] [WARN ] Disk usage above 80%
[2025-05-21 14:32:01.851] [ERROR] Connection refused
```

## Project structure

```
async-logger/
├── include/
│   └── logger.h        # Public API
├── src/
│   ├── logger.cpp      # Implementation
│   └── main.cpp        # Demo — 8 threads logging concurrently
└── CMakeLists.txt
```

## Key C++17 features used

- `std::optional` in config handling
- Structured move semantics (`std::move` on queue entries)
- `std::atomic` for lock-free flag and counter
- `std::condition_variable` with predicate lambda
- RAII: file handle and thread lifetime tied to object lifetime
