#include "logger.h"

#include <iostream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <stdexcept>

namespace asynclog {

std::string levelToString(Level level) {
    switch (level) {
        case Level::DEBUG: return "DEBUG";
        case Level::INFO:  return "INFO ";
        case Level::WARN:  return "WARN ";
        case Level::ERROR: return "ERROR";
    }
    return "?????";
}

Logger::Logger(Config config)
    : config_(std::move(config))
    , minLevel_(config_.minLevel)
{
    file_.open(config_.filepath, std::ios::app);
    if (!file_.is_open()) {
        throw std::runtime_error("Logger: cannot open log file: " + config_.filepath);
    }

    // Start the background worker thread.
    // The thread runs workerLoop(), which blocks on the condition variable
    // until messages arrive or the logger is destroyed.
    worker_ = std::thread(&Logger::workerLoop, this);
}

Logger::~Logger() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        running_ = false;
    }
    cv_.notify_one();   // wake the worker so it can drain and exit
    if (worker_.joinable()) {
        worker_.join();
    }
}

void Logger::log(Level level, const std::string& message) {
    if (level < minLevel_.load()) return;

    LogMessage entry{ level, message, currentTimestamp() };

    {
        std::lock_guard<std::mutex> lock(mutex_);

        // Back-pressure: drop the message if the queue is full
        // rather than blocking the caller indefinitely.
        if (queue_.size() >= config_.maxQueueSize) {
            ++dropped_;
            return;
        }
        queue_.push(std::move(entry));
    }
    cv_.notify_one();
}

void Logger::flush() {
    // Spin until the queue is drained by the worker.
    // A condition variable would be cleaner for production use,
    // but this keeps the interface simple for a portfolio project.
    while (true) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) break;
    }
    file_.flush();
}

void Logger::setMinLevel(Level level) {
    minLevel_.store(level);
}

void Logger::workerLoop() {
    while (true) {
        std::unique_lock<std::mutex> lock(mutex_);

        // Block until there is work to do or shutdown is requested.
        cv_.wait(lock, [this] {
            return !queue_.empty() || !running_.load();
        });

        // Drain everything currently in the queue before checking running_,
        // so no messages are lost on graceful shutdown.
        while (!queue_.empty()) {
            LogMessage msg = std::move(queue_.front());
            queue_.pop();
            lock.unlock();  // release the lock while doing I/O

            std::string line = "[" + msg.timestamp + "] "
                             + "[" + levelToString(msg.level) + "] "
                             + msg.text + "\n";

            if (config_.toConsole) {
                std::cout << line;
            }
            file_ << line;

            lock.lock();    // reacquire before checking the queue again
        }

        if (!running_.load()) break;
    }

    file_.flush();
}

std::string Logger::currentTimestamp() const {
    using namespace std::chrono;
    auto now   = system_clock::now();
    auto timer = system_clock::to_time_t(now);
    auto ms    = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::ostringstream oss;
    std::tm bt{};
#ifdef _WIN32
    localtime_s(&bt, &timer);
#else
    localtime_r(&timer, &bt);
#endif
    oss << std::put_time(&bt, "%Y-%m-%d %H:%M:%S")
        << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

} // namespace asynclog
