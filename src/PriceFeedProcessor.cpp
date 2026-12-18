#include "PriceFeedProcessor.hpp"

#include "Logger.hpp"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <limits>
#include <sstream>
#include <utility>

namespace {

using SteadyClock = std::chrono::steady_clock;
using SystemClock = std::chrono::system_clock;

bool isAllDigits(std::string_view sv) {
    if (sv.empty()) {
        return false;
    }
    for (unsigned char ch : sv) {
        if (!std::isdigit(ch)) {
            return false;
        }
    }
    return true;
}

bool parseNonNegativeInt64(std::string_view sv, long long& out) {
    if (!isAllDigits(sv)) {
        return false;
    }

    std::string temp(sv);
    errno = 0;
    char* endPtr = nullptr;
    const unsigned long long val = std::strtoull(temp.c_str(), &endPtr, 10);
    if (errno == ERANGE || endPtr == temp.c_str() || *endPtr != '\0') {
        return false;
    }
    if (val > static_cast<unsigned long long>(std::numeric_limits<long long>::max())) {
        return false;
    }

    out = static_cast<long long>(val);
    return true;
}

bool parsePositiveDecimalMax4(std::string_view sv, double& out) {
    if (sv.empty()) {
        return false;
    }

    const std::size_t dotPos = sv.find('.');
    std::string_view intPart = sv;
    std::string_view fracPart;

    if (dotPos != std::string_view::npos) {
        if (sv.find('.', dotPos + 1) != std::string_view::npos) {
            return false;
        }
        intPart = sv.substr(0, dotPos);
        fracPart = sv.substr(dotPos + 1);

        if (intPart.empty() || fracPart.empty() || fracPart.size() > 4) {
            return false;
        }
        if (!isAllDigits(intPart) || !isAllDigits(fracPart)) {
            return false;
        }
    } else {
        if (!isAllDigits(intPart)) {
            return false;
        }
    }

    std::string temp(sv);
    errno = 0;
    char* endPtr = nullptr;
    const double val = std::strtod(temp.c_str(), &endPtr);
    if (errno == ERANGE || endPtr == temp.c_str() || *endPtr != '\0') {
        return false;
    }
    if (!(val > 0.0)) {
        return false;
    }

    out = val;
    return true;
}

std::string_view trimAsciiWhitespace(std::string_view sv) {
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front())) != 0) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back())) != 0) {
        sv.remove_suffix(1);
    }
    return sv;
}

std::tm toLocalTime(std::time_t timeVal) {
    std::tm tmVal{};
#if defined(_WIN32)
    localtime_s(&tmVal, &timeVal);
#else
    localtime_r(&timeVal, &tmVal);
#endif
    return tmVal;
}

} // namespace

PriceFeedProcessor::PriceFeedProcessor(std::unique_ptr<PriceFeed> feed,
                                       QuoteCache& cache,
                                       std::atomic<bool>& paused,
                                       std::mutex& pauseMutex,
                                       std::condition_variable& pauseCv,
                                       std::atomic<bool>& shutdown)
    : feed_(std::move(feed))
    , cache_(cache)
    , paused_(paused)
    , pauseMutex_(pauseMutex)
    , pauseCv_(pauseCv)
    , shutdown_(shutdown) {}

std::optional<ParsedQuoteLine> PriceFeedProcessor::parseAndValidateLine(std::string_view line) {
    if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }

    const std::string_view trimmed = trimAsciiWhitespace(line);
    if (trimmed.empty()) {
        return std::nullopt;
    }

    const std::size_t p1 = line.find('|');
    if (p1 == std::string_view::npos) {
        return std::nullopt;
    }
    const std::size_t p2 = line.find('|', p1 + 1);
    if (p2 == std::string_view::npos) {
        return std::nullopt;
    }
    const std::size_t p3 = line.find('|', p2 + 1);
    if (p3 == std::string_view::npos) {
        return std::nullopt;
    }
    if (line.find('|', p3 + 1) != std::string_view::npos) {
        return std::nullopt;
    }

    const std::string_view tsField = line.substr(0, p1);
    const std::string_view symbolField = line.substr(p1 + 1, p2 - (p1 + 1));
    const std::string_view bidField = line.substr(p2 + 1, p3 - (p2 + 1));
    const std::string_view offerField = line.substr(p3 + 1);

    if (symbolField.empty()) {
        return std::nullopt;
    }

    long long offset = 0;
    if (!parseNonNegativeInt64(tsField, offset)) {
        return std::nullopt;
    }

    double bid = 0.0;
    double offer = 0.0;
    if (!parsePositiveDecimalMax4(bidField, bid) || !parsePositiveDecimalMax4(offerField, offer)) {
        return std::nullopt;
    }

    ParsedQuoteLine parsed;
    parsed.offsetMs = offset;
    parsed.symbol = std::string(symbolField);
    parsed.bid = bid;
    parsed.offer = offer;
    return parsed;
}

std::string PriceFeedProcessor::formatTimestamp(SystemClock::time_point tp) {
    const auto wholeSeconds = std::chrono::time_point_cast<std::chrono::seconds>(tp);
    const auto ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(tp - wholeSeconds).count();
    const std::time_t timeVal = SystemClock::to_time_t(wholeSeconds);
    const std::tm tmLocal = toLocalTime(timeVal);

    std::ostringstream oss;
    oss << std::put_time(&tmLocal, "%Y%m%d-%H:%M:%S")
        << '.' << std::setfill('0') << std::setw(3) << ms;
    return oss.str();
}

void PriceFeedProcessor::waitWhilePausedOrShutdown(SteadyClock::time_point& monotonicAnchor,
                                                   SystemClock::time_point& wallAnchor) {
    std::unique_lock<std::mutex> lock(pauseMutex_);
    if (!paused_.load(std::memory_order_acquire) && !shutdown_.load(std::memory_order_acquire)) {
        return;
    }

    const auto pauseStartedMonotonic = SteadyClock::now();
    const auto pauseStartedWall = SystemClock::now();
    pauseCv_.wait(lock, [this]() {
        return !paused_.load(std::memory_order_acquire) ||
               shutdown_.load(std::memory_order_acquire);
    });
    monotonicAnchor += (SteadyClock::now() - pauseStartedMonotonic);
    wallAnchor += (SystemClock::now() - pauseStartedWall);
}

// entry point for a worker thread
void PriceFeedProcessor::operator()() {
    if (!feed_ || !feed_->isOpen()) {
        Logger::instance().log("WARN: PriceFeedProcessor invoked with closed or null feed");
        return;
    }

    const std::string sourceId = feed_->sourceId();
    Logger::instance().log("INFO: Started feed processor for source '" + sourceId + "'");

    SteadyClock::time_point monotonicStart = SteadyClock::now();
    SystemClock::time_point wallStart = SystemClock::now();
    bool anchorInitialized = false;

    std::string line;
    while (!shutdown_.load(std::memory_order_acquire)) {
        waitWhilePausedOrShutdown(monotonicStart, wallStart);
        if (shutdown_.load(std::memory_order_acquire)) {
            break;
        }

        if (!std::getline(feed_->stream(), line)) {
            break;
        }

        const auto parsedOpt = parseAndValidateLine(line);
        if (!parsedOpt.has_value()) {
            continue;
        }

        if (!anchorInitialized) {
            monotonicStart = SteadyClock::now();
            wallStart = SystemClock::now();
            anchorInitialized = true;
        }

        const auto offsetDuration = std::chrono::milliseconds(parsedOpt->offsetMs);

        while (!shutdown_.load(std::memory_order_acquire)) {
            waitWhilePausedOrShutdown(monotonicStart, wallStart);
            if (shutdown_.load(std::memory_order_acquire)) {
                break;
            }

            const auto targetTime = monotonicStart + offsetDuration;
            const auto now = SteadyClock::now();
            if (now >= targetTime) {
                break;
            }

            std::unique_lock<std::mutex> lock(pauseMutex_);
            pauseCv_.wait_until(lock, targetTime, [this]() {
                return paused_.load(std::memory_order_acquire) ||
                       shutdown_.load(std::memory_order_acquire);
            });
        }

        if (shutdown_.load(std::memory_order_acquire)) {
            break;
        }

        Quote quote;
        quote.timestamp = formatTimestamp(wallStart + offsetDuration);
        quote.symbol = std::move(parsedOpt->symbol);
        quote.bid = parsedOpt->bid;
        quote.offer = parsedOpt->offer;

        if (!cache_.update(sourceId, quote)) {
            Logger::instance().log("WARN: Failed to update cache for source '" + sourceId + "', symbol '" + quote.symbol + "'");
        }
    }

    if (shutdown_.load(std::memory_order_acquire)) {
        Logger::instance().log("INFO: Stopped feed processor for source '" + sourceId +
                               "' due to shutdown");
    } else {
        Logger::instance().log("INFO: Completed feed processor (EOF) for source '" + sourceId + "'");
    }
}