#include "Logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <thread>

Logger& Logger::instance() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    shutdown();
}

bool Logger::init(const std::filesystem::path& log_path) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (initialized_ && stream_.is_open()) {
        return false;
    }

    if (log_path.empty()) {
        return false;
    }

    // Fail if parent path exists as a non-directory or if target is an existing directory.
    std::error_code ec;
    if (std::filesystem::exists(log_path, ec) && std::filesystem::is_directory(log_path, ec)) {
        return false;
    }

    stream_.open(log_path, std::ios::out | std::ios::app);
    if (!stream_.is_open()) {
        return false;
    }

    initialized_ = true;

    stream_ << std::string(80, '-') << '\n';
    write_line_locked("APPLICATION STARTED");
    return true;
}

void Logger::shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (stream_.is_open()) {
        stream_.flush();
        stream_.close();
    }
    initialized_ = false;
}

void Logger::log(std::string_view message) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_ || !stream_.is_open()) {
        return;
    }
    write_line_locked(message);
}

bool Logger::is_initialized() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return initialized_ && stream_.is_open();
}

std::string Logger::format_timestamp_local_ms() {
    using clock = std::chrono::system_clock;
    const auto now = clock::now();
    const auto now_time_t = clock::to_time_t(now);

    const auto ms_total = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    const auto ms_part = static_cast<int>(ms_total.count() % 1000);
    const int non_neg_ms = ms_part < 0 ? ms_part + 1000 : ms_part;

    std::tm local_tm{};
#if defined(_WIN32)
    localtime_s(&local_tm, &now_time_t);
#else
    localtime_r(&now_time_t, &local_tm);
#endif

    std::ostringstream oss;
    oss << std::put_time(&local_tm, "%Y%m%d-%H%M%S")
        << std::setw(3) << std::setfill('0') << non_neg_ms;
    return oss.str();
}

void Logger::write_line_locked(std::string_view message) {
    stream_ << format_timestamp_local_ms() << ' '
            << std::this_thread::get_id() << ' '
            << message << '\n'
            << std::flush;
}
