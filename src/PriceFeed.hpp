#pragma once

#include <fstream>
#include <string>

class PriceFeed {
public:
    PriceFeed(std::string sourceId, std::ifstream stream);

    PriceFeed(const PriceFeed&) = delete;
    PriceFeed& operator=(const PriceFeed&) = delete;

    PriceFeed(PriceFeed&&) noexcept = default;
    PriceFeed& operator=(PriceFeed&&) noexcept = default;

    ~PriceFeed() = default;

    const std::string& sourceId() const noexcept;
    std::ifstream& stream() noexcept;
    bool isOpen() const noexcept;

private:
    std::string sourceId_;
    std::ifstream stream_;
};
