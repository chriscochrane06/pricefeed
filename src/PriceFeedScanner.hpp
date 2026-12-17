#pragma once

#include "PriceFeed.hpp"

#include <filesystem>
#include <vector>

class PriceFeedScanner {
public:
    std::vector<PriceFeed> scan(const std::filesystem::path& directory) const;
};