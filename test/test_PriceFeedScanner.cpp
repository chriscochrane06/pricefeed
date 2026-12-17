#include "doctest/doctest.h"

#include "PriceFeed.hpp"
#include "PriceFeedScanner.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

namespace {

fs::path makeTempDir(const std::string& suffix) {
    const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path dir = fs::temp_directory_path() / ("feed_scanner_test_" + suffix + "_" + std::to_string(ticks));
    fs::create_directories(dir);
    return dir;
}

void writeFile(const fs::path& path, const std::string& content) {
    std::ofstream out(path);
    out << content;
}

struct TempDirGuard {
    fs::path path;
    ~TempDirGuard() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

} // namespace

TEST_CASE("PriceFeedScanner returns empty vector when directory does not exist") {
    PriceFeedScanner scanner;
    const fs::path missing = fs::temp_directory_path() / "non_existent_feed_dir_987654321";

    const auto feeds = scanner.scan(missing);
    CHECK(feeds.empty());
}

TEST_CASE("PriceFeedScanner returns empty vector when path is a regular file") {
    TempDirGuard guard{makeTempDir("file_not_dir")};
    const fs::path filePath = guard.path / "not_a_dir.txt";
    writeFile(filePath, "hello");

    PriceFeedScanner scanner;
    const auto feeds = scanner.scan(filePath);
    CHECK(feeds.empty());
}

TEST_CASE("PriceFeedScanner returns empty vector when directory has no .feed files") {
    TempDirGuard guard{makeTempDir("no_feeds")};
    writeFile(guard.path / "readme.txt", "ignored");
    writeFile(guard.path / "quotes.csv", "1000|AAPL|1.0000|2.0000\n");

    PriceFeedScanner scanner;
    const auto feeds = scanner.scan(guard.path);
    CHECK(feeds.empty());
}

TEST_CASE("PriceFeedScanner ignores directories ending with .feed and non-.feed files") {
    TempDirGuard guard{makeTempDir("filter_entries")};
    fs::create_directories(guard.path / "SubDir.feed");
    writeFile(guard.path / "other.dat", "data");
    writeFile(guard.path / "BBerg.feed", "1000|AAPL|150.0000|150.5000\n");

    PriceFeedScanner scanner;
    auto feeds = scanner.scan(guard.path);

    REQUIRE(feeds.size() == 1);
    CHECK(feeds[0].sourceId() == "BBerg");
    CHECK(feeds[0].isOpen());
}

TEST_CASE("PriceFeedScanner discovers and opens multiple .feed files with stem as source ID") {
    TempDirGuard guard{makeTempDir("multiple_feeds")};
    writeFile(guard.path / "BBerg.feed", "1000|EURUSD|1.1000|1.1005\n");
    writeFile(guard.path / "Reuters.feed", "2000|GBPUSD|1.2500|1.2505\n");

    PriceFeedScanner scanner;
    auto feeds = scanner.scan(guard.path);

    REQUIRE(feeds.size() == 2);

    bool foundBBerg = false;
    bool foundReuters = false;
    for (auto& feed : feeds) {
        CHECK(feed.isOpen());
        if (feed.sourceId() == "BBerg") {
            foundBBerg = true;
            std::string firstLine;
            CHECK(static_cast<bool>(std::getline(feed.stream(), firstLine)));
            CHECK(firstLine == "1000|EURUSD|1.1000|1.1005");
        } else if (feed.sourceId() == "Reuters") {
            foundReuters = true;
            std::string firstLine;
            CHECK(static_cast<bool>(std::getline(feed.stream(), firstLine)));
            CHECK(firstLine == "2000|GBPUSD|1.2500|1.2505");
        }
    }

    CHECK(foundBBerg);
    CHECK(foundReuters);
}