#include "PriceFeedScanner.hpp"

#include "Logger.hpp"

#include <fstream>
#include <system_error>
#include <utility>

namespace fs = std::filesystem;

std::vector<PriceFeed> PriceFeedScanner::scan(const fs::path& directory) const {
    std::vector<PriceFeed> feeds;

    std::error_code ec;
    if (!fs::exists(directory, ec) || ec) {
        Logger::instance().log("ERROR: Feed directory does not exist or cannot be accessed: " +
                               directory.string());
        return feeds;
    }

    if (!fs::is_directory(directory, ec) || ec) {
        Logger::instance().log("ERROR: Feed path is not a directory: " + directory.string());
        return feeds;
    }

    fs::directory_iterator it(directory, ec);
    if (ec) {
        Logger::instance().log("ERROR: Failed to iterate feed directory: " + directory.string() +
                               " (" + ec.message() + ")");
        return feeds;
    }

    for (const auto& entry : it) {
        std::error_code entryEc;
        if (!entry.is_regular_file(entryEc) || entryEc) {
            continue;
        }

        const fs::path& filePath = entry.path();
        if (filePath.extension() != ".feed") {
            continue;
        }

        const std::string sourceId = filePath.stem().string();
        if (sourceId.empty()) {
            Logger::instance().log("WARN: Skipping feed file with empty source ID: " +
                                   filePath.string());
            continue;
        }

        std::ifstream stream(filePath, std::ios::in);
        if (!stream.is_open()) {
            Logger::instance().log("WARN: Failed to open feed file: " + filePath.string());
            continue;
        }

        Logger::instance().log("INFO: Opened price feed '" + sourceId + "' from " +
                               filePath.string());
        feeds.emplace_back(sourceId, std::move(stream));
    }

    if (feeds.empty()) {
        Logger::instance().log("ERROR: No valid feed files opened in directory: " +
                               directory.string());
    }

    return feeds;
}
