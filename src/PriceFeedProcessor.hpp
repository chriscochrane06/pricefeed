#pragma once

#include "PriceFeed.hpp"
#include "Quote.hpp"
#include "QuoteCache.hpp"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

struct ParsedQuoteLine {
    long long offsetMs{0};
    std::string symbol;
    double bid{0.0};
    double offer{0.0};
};

class PriceFeedProcessor {
public:
    PriceFeedProcessor(std::unique_ptr<PriceFeed> feed,
                       QuoteCache& cache,
                       std::atomic<bool>& paused,
                       std::mutex& pauseMutex,
                       std::condition_variable& pauseCv,
                       std::atomic<bool>& shutdown);

    PriceFeedProcessor(const PriceFeedProcessor&) = delete;
    PriceFeedProcessor& operator=(const PriceFeedProcessor&) = delete;
    PriceFeedProcessor(PriceFeedProcessor&&) = delete;
    PriceFeedProcessor& operator=(PriceFeedProcessor&&) = delete;

    void operator()();

    static std::optional<ParsedQuoteLine> parseAndValidateLine(std::string_view line);
    static std::string formatTimestamp(std::chrono::system_clock::time_point tp);

private:
    void waitWhilePausedOrShutdown(std::chrono::steady_clock::time_point& monotonicAnchor,
                                   std::chrono::system_clock::time_point& wallAnchor);

    std::unique_ptr<PriceFeed> feed_;
    QuoteCache& cache_;
    std::atomic<bool>& paused_;
    std::mutex& pauseMutex_;
    std::condition_variable& pauseCv_;
    std::atomic<bool>& shutdown_;
};