#pragma once

#include "Quote.hpp"

#include <string>

class QuoteCache {
public:
    void update(const std::string& sourceId, const Quote& quote);
};
