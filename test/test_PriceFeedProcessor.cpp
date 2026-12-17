#include <doctest/doctest.h>

#include "Cli.hpp"
#include "PriceFeed.hpp"
#include "PriceFeedProcessor.hpp"
#include "QuoteCache.hpp"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace {

fs::path writeTempFeed(const std::string& name, const std::string& content) {
    const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path path = fs::temp_directory_path() / (name + "_" + std::to_string(ticks) + ".feed");
    std::ofstream out(path);
    out << content;
    out.close();
    return path;
}

struct FileGuard {
    fs::path path;
    ~FileGuard() {
        std::error_code ec;
        fs::remove(path, ec);
    }
};

} // namespace

TEST_CASE("PriceFeedProcessor::parseAndValidateLine accepts valid quotes") {
    {
        const auto q = PriceFeedProcessor::parseAndValidateLine("0|AAPL|150.25|150.30");
        REQUIRE(q.has_value());
        CHECK(q->offsetMs == 0);
        CHECK(q->symbol == "AAPL");
        CHECK(q->bid == doctest::Approx(150.25));
        CHECK(q->offer == doctest::Approx(150.30));
    }

    {
        const auto q = PriceFeedProcessor::parseAndValidateLine("1250|EUR/USD|1.0845|1.0847\r");
        REQUIRE(q.has_value());
        CHECK(q->offsetMs == 1250);
        CHECK(q->symbol == "EUR/USD");
        CHECK(q->bid == doctest::Approx(1.0845));
        CHECK(q->offer == doctest::Approx(1.0847));
    }

    {
        const auto q = PriceFeedProcessor::parseAndValidateLine("500|MSFT|100|101");
        REQUIRE(q.has_value());
        CHECK(q->offsetMs == 500);
        CHECK(q->symbol == "MSFT");
        CHECK(q->bid == doctest::Approx(100.0));
        CHECK(q->offer == doctest::Approx(101.0));
    }
}

TEST_CASE("PriceFeedProcessor::parseAndValidateLine rejects blank and malformed lines") {
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("   \t  ").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("1000|AAPL|foo|56.79").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("1000|AAPL|12.34567|56.79").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("1000|AAPL|0|56.79").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("1000|AAPL|-1.23|56.79").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("1000||12.34|56.79").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("-10|AAPL|12.34|56.79").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("1000|AAPL|12.34").has_value());
    CHECK_FALSE(PriceFeedProcessor::parseAndValidateLine("1000|AAPL|12.34|56.79|extra").has_value());
}

TEST_CASE("PriceFeedProcessor paces quotes by timestamp offset and skips invalid lines") {
    const fs::path feedPath = writeTempFeed(
        "paced_feed",
        "\n"
        "50|AAPL|100.0000|100.5000\n"
        "100|AAPL|invalid|100.6000\n"
        "150|AAPL|101.0000|101.5000\n");
    FileGuard guard{feedPath};

    std::ifstream stream(feedPath);
    REQUIRE(stream.is_open());

    auto feed = std::make_unique<PriceFeed>("TestVenue", std::move(stream));
    QuoteCache cache;
    std::atomic<bool> paused{false};
    std::mutex pauseMutex;
    std::condition_variable pauseCv;
    std::atomic<bool> shutdown{false};

    PriceFeedProcessor processor(std::move(feed), cache, paused, pauseMutex, pauseCv, shutdown);

    const auto start = std::chrono::steady_clock::now();
    processor();
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start);

    CHECK(elapsed.count() >= 130);
}

TEST_CASE("PriceFeedProcessor::formatTimestamp formats YYYYMMDD-hh:mm:ss.sss") {
    using namespace std::chrono;
    const auto tp = system_clock::from_time_t(0) + milliseconds(123);
    const std::string formatted = PriceFeedProcessor::formatTimestamp(tp);
    CHECK(formatted.size() == 21);
    CHECK(formatted[8] == '-');
    CHECK(formatted[11] == ':');
    CHECK(formatted[14] == ':');
    CHECK(formatted[17] == '.');
    CHECK(formatted.substr(18) == "123");
}

TEST_CASE("Cli supports specify_feeds, start, stop, and quit") {
    const fs::path feedPath = writeTempFeed(
        "cli_feed",
        "10|AAPL|120.0000|120.2500\n"
        "20|AAPL|120.1000|120.3000\n");
    FileGuard guard{feedPath};

    std::ifstream stream(feedPath);
    REQUIRE(stream.is_open());

    std::vector<PriceFeed> feeds;
    feeds.emplace_back("BBerg", std::move(stream));

    Cli cli;
    cli.specify_feeds(std::move(feeds));

    std::istringstream input("start\nstop\nstart\nquit\n");
    std::ostringstream output;

    const int exitCode = cli.run(input, output);
    CHECK(exitCode == 0);
    CHECK(output.str().find("Started feed consumption") != std::string::npos);
    CHECK(output.str().find("Paused feed consumption") != std::string::npos);
    CHECK(output.str().find("Resumed feed consumption") != std::string::npos);
}