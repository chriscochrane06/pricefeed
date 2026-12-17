#pragma once

#include "PriceFeed.hpp"
#include "PriceFeedProcessor.hpp"
#include "QuoteCache.hpp"

#include <atomic>
#include <condition_variable>
#include <iosfwd>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

class Cli {
public:
    Cli() = default;
    ~Cli();

    Cli(const Cli&) = delete;
    Cli& operator=(const Cli&) = delete;

    void specify_feeds(std::vector<PriceFeed> feeds);
    int run(std::istream& in, std::ostream& out);

private:
    enum class Action {
        Continue,
        Quit
    };

    static std::string trim(std::string_view input);
    static std::string to_lower(std::string_view input);

    Action handle_line(std::string_view line, std::ostream& out);
    Action handle_help(const std::string& rest, std::ostream& out) const;
    Action handle_start(const std::string& rest, std::ostream& out);
    Action handle_stop(const std::string& rest, std::ostream& out);
    Action handle_query(const std::string& rest, std::ostream& out) const;
    Action handle_quit(const std::string& rest, std::ostream& out);

    void joinWorkers();

    QuoteCache cache_;
    std::vector<PriceFeed> pendingFeeds_;
    std::vector<std::unique_ptr<PriceFeedProcessor>> processors_;
    std::vector<std::thread> workers_;

    bool started_{false};
    std::atomic<bool> paused_{false};
    std::atomic<bool> shutdown_{false};
    std::mutex pauseMutex_;
    std::condition_variable pauseCv_;
};