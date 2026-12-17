#pragma once

#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <string_view>

class Logger {
public:
    static Logger& instance();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

    // Opens the log file in append mode, writes an 80-dash line, and logs "APPLICATION STARTED".
    // Returns false if the file cannot be opened or if called when already initialized.
    bool init(const std::filesystem::path& log_path);

    // Closes the log file if open. Safe to call multiple times (e.g., in tests or shutdown).
    void shutdown();

    // Thread-safe, immediately flushed log entry: "<YYYYMMDD-hhmmssmmm> <thread_id> <message>"
    void log(std::string_view message);

    bool is_initialized() const;

private:
    Logger() = default;
    ~Logger();

    static std::string format_timestamp_local_ms();
    void write_line_locked(std::string_view message);

    mutable std::mutex mutex_;
    std::ofstream stream_;
    bool initialized_ = false;
};