#include "Cli.hpp"

#include "Logger.hpp"

#include <algorithm>
#include <cctype>
#include <istream>
#include <memory>
#include <ostream>
#include <sstream>
#include <utility>

Cli::~Cli() {
    shutdown_.store(true, std::memory_order_release);
    pauseCv_.notify_all();
    joinWorkers();
}

void Cli::specify_feeds(std::vector<PriceFeed> feeds) {
    pendingFeeds_ = std::move(feeds);
}

void Cli::joinWorkers() {
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    workers_.clear();
    processors_.clear();
}

std::string Cli::trim(std::string_view input) {
    const auto is_space = [](unsigned char ch) {
        return std::isspace(ch) != 0;
    };

    const auto begin = std::find_if_not(input.begin(), input.end(), is_space);
    if (begin == input.end()) {
        return {};
    }

    const auto end = std::find_if_not(input.rbegin(), input.rend(), is_space).base();
    return std::string(begin, end);
}

std::string Cli::to_lower(std::string_view input) {
    std::string result(input);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return result;
}

int Cli::run(std::istream& in, std::ostream& out) {
    std::string line;

    while (true) {
        out << "> " << std::flush;

        if (!std::getline(in, line)) {
            // EOF (e.g., Ctrl+D) behaves identically to `quit`.
            shutdown_.store(true, std::memory_order_release);
            pauseCv_.notify_all();
            break;
        }

        const std::string trimmed = trim(line);
        if (trimmed.empty()) {
            continue;
        }

        if (handle_line(trimmed, out) == Action::Quit) {
            break;
        }
    }

    joinWorkers();
    return 0;
}

Cli::Action Cli::handle_line(std::string_view line, std::ostream& out) {
    std::istringstream iss{std::string(line)};
    std::string raw_command;
    iss >> raw_command;

    std::string rest;
    std::getline(iss, rest);
    rest = trim(rest);

    const std::string command = to_lower(raw_command);

    if (command == "help") {
        return handle_help(rest, out);
    }
    if (command == "start") {
        return handle_start(rest, out);
    }
    if (command == "stop") {
        return handle_stop(rest, out);
    }
    if (command == "query") {
        return handle_query(rest, out);
    }
    if (command == "quit") {
        return handle_quit(rest, out);
    }

    out << "Unknown command '" << raw_command << "'\n";
    return Action::Continue;
}

Cli::Action Cli::handle_help(const std::string& rest, std::ostream& out) const {
    if (!rest.empty()) {
        out << "Usage: help\n";
        return Action::Continue;
    }

    out << "Available commands:\n"
        << "  help            - Display this help message\n"
        << "  start           - Start consuming market data\n"
        << "  stop            - Stop/pause consuming market data\n"
        << "  query <symbol>  - Display quote info for the given instrument\n"
        << "  quit            - Exit the application\n";
    return Action::Continue;
}

Cli::Action Cli::handle_start(const std::string& rest, std::ostream& out) {
    if (!rest.empty()) {
        out << "Usage: start\n";
        return Action::Continue;
    }

    if (started_) {
        if (paused_.load(std::memory_order_acquire)) {
            {
                std::lock_guard<std::mutex> lock(pauseMutex_);
                paused_.store(false, std::memory_order_release);
            }
            pauseCv_.notify_all();
            Logger::instance().log("INFO: Resumed price feed consumption");
            out << "Resumed feed consumption\n";
        } else {
            out << "Feed consumption is already running\n";
        }
        return Action::Continue;
    }

    if (pendingFeeds_.empty()) {
        out << "No feeds available to start\n";
        return Action::Continue;
    }

    paused_.store(false, std::memory_order_release);
    shutdown_.store(false, std::memory_order_release);
    started_ = true;

    workers_.reserve(pendingFeeds_.size());
    processors_.reserve(pendingFeeds_.size());

    for (auto& feed : pendingFeeds_) {
        auto feedPtr = std::make_unique<PriceFeed>(std::move(feed));
        auto processor = std::make_unique<PriceFeedProcessor>(
            std::move(feedPtr), cache_, paused_, pauseMutex_, pauseCv_, shutdown_);
        PriceFeedProcessor& procRef = *processor;
        processors_.push_back(std::move(processor));
        workers_.emplace_back(std::ref(procRef));
    }
    pendingFeeds_.clear();

    Logger::instance().log("INFO: Started price feed worker threads");
    out << "Started feed consumption\n";
    return Action::Continue;
}

Cli::Action Cli::handle_stop(const std::string& rest, std::ostream& out) {
    if (!rest.empty()) {
        out << "Usage: stop\n";
        return Action::Continue;
    }

    if (!started_) {
        out << "Feed consumption has not been started\n";
        return Action::Continue;
    }

    {
        std::lock_guard<std::mutex> lock(pauseMutex_);
        paused_.store(true, std::memory_order_release);
    }
    pauseCv_.notify_all();

    Logger::instance().log("INFO: Paused price feed consumption");
    out << "Paused feed consumption\n";
    return Action::Continue;
}

Cli::Action Cli::handle_query(const std::string& rest, std::ostream& out) const {
    std::istringstream iss{rest};
    std::string symbol;
    std::string extra;

    if (!(iss >> symbol) || (iss >> extra)) {
        out << "Usage: query <symbol>\n";
        return Action::Continue;
    }

    auto queryRes = cache_.query(symbol);
    if (!queryRes.best_bid.has_value() && !queryRes.best_offer.has_value()) {
        out << "No quotes found for symbol '" << symbol << "'\n";
        return Action::Continue;
    } else {
        out << "  Best bid: ";
        if (queryRes.best_bid.has_value()) {
            out << queryRes.best_bid->quote.bid << " from " << queryRes.best_bid->sourceId << " received "<< queryRes.best_bid->quote.timestamp;
        } else {
            out << "N/A";
        }
        out << "\n";
        out << "  Best offer: ";
        if (queryRes.best_offer.has_value()) {
            out << queryRes.best_offer->quote.offer << " from " << queryRes.best_offer->sourceId << " received "<< queryRes.best_offer->quote.timestamp;
        } else {
            out << "N/A";
        }
        out << "\n";
    }
    
    return Action::Continue;
}

Cli::Action Cli::handle_quit(const std::string& rest, std::ostream& out) {
    if (!rest.empty()) {
        out << "Usage: quit\n";
        return Action::Continue;
    }

    shutdown_.store(true, std::memory_order_release);
    pauseCv_.notify_all();
    return Action::Quit;
}