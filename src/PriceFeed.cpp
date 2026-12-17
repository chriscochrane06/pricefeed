#include "PriceFeed.hpp"

#include <utility>

PriceFeed::PriceFeed(std::string sourceId, std::ifstream stream)
    : sourceId_(std::move(sourceId))
    , stream_(std::move(stream)) {}

const std::string& PriceFeed::sourceId() const noexcept {
    return sourceId_;
}

std::ifstream& PriceFeed::stream() noexcept {
    return stream_;
}

bool PriceFeed::isOpen() const noexcept {
    return stream_.is_open();
}
