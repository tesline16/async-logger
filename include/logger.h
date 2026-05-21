#pragma once

#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <fstream>
#include <atomic>
#include <cstddef>

namespace asynclog {

enum class Level { DEBUG, INFO, WARN, ERROR };

std::string levelToString(Level level);

struct LogMessage {
    Level       level;
    std::string text;
    std::string timestamp;
};

struct Config {
    std::string filepath     = "app.log";
    bool        toConsole    = true;
    Level       minLevel     = Level::DEBUG;
    std::size_t maxQueueSize = 1024;
};

class Logger {
public:
    explicit Logger(Config config = Config{});
    ~Logger();

    Logger(const Logger&)            = delete;
    Logger& operator=(const Logger&) = delete;

    void log(Level level, const std::string& message);

    void debug(const std::string& msg) { log(Level::DEBUG, msg); }
    void info (const std::string& msg) { log(Level::INFO,  msg); }
    void warn (const std::string& msg) { log(Level::WARN,  msg); }
    void error(const std::string& msg) { log(Level::ERROR, msg); }

    void        flush();
    void        setMinLevel(Level level);
    std::size_t droppedCount() const { return dropped_.load(); }

private:
    void        workerLoop();
    std::string currentTimestamp() const;

    Config                   config_;
    std::ofstream            file_;
    std::queue<LogMessage>   queue_;
    std::mutex               mutex_;
    std::condition_variable  cv_;
    std::thread              worker_;
    std::atomic<bool>        running_{ true };
    std::atomic<std::size_t> dropped_{ 0 };
    std::atomic<Level>       minLevel_;
};

} // namespace asynclog
