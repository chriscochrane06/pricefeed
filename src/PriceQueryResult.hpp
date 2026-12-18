#pragma once

#include "Quote.hpp"

#include <optional>
#include <string>

struct PriceQueryQuote {
    std::string sourceId;
    Quote quote;
};

struct PriceQueryResult {
    std::optional<PriceQueryQuote> best_bid;
    std::optional<PriceQueryQuote> best_offer;
};
