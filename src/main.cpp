#include "logger.h"

#include <iostream>
#include <vector>
#include <thread>
#include <sstream>

// Simulate multiple threads all logging concurrently —
// the classic use case for an async thread-safe logger.
void simulateConcurrentLogging(asynclog::Logger& logger, int threadId, int messageCount) {
    for (int i = 0; i < messageCount; ++i) {
        std::ostringstream oss;
        oss << "Thread-" << threadId << " message " << i;

        if (i % 10 == 0)      logger.warn(oss.str());
        else if (i % 7 == 0)  logger.error(oss.str());
        else                   logger.info(oss.str());
    }
}

int main() {
    asynclog::Config config;
    config.filepath     = "demo.log";
    config.toConsole    = true;
    config.minLevel     = asynclog::Level::DEBUG;
    config.maxQueueSize = 2048;

    asynclog::Logger logger(config);

    logger.info("Logger started");
    logger.debug("Config: 8 threads x 50 messages");

    // Spawn 8 threads, each logging 50 messages concurrently
    const int numThreads    = 8;
    const int msgsPerThread = 50;

    std::vector<std::thread> threads;
    threads.reserve(numThreads);

    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back(simulateConcurrentLogging,
                             std::ref(logger), t, msgsPerThread);
    }

    for (auto& t : threads) t.join();

    logger.flush();
    logger.info("All threads done. Dropped messages: "
                + std::to_string(logger.droppedCount()));

    std::cout << "\nAll done. Check demo.log for output.\n";
    return 0;
}
