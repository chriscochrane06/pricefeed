#include "QuoteCache.hpp"

#include "Logger.hpp"

#include <iomanip>
#include <sstream>

void QuoteCache::update(const std::string& sourceId, const Quote& quote) {
    std::ostringstream oss;
    oss << "INFO: Quote received | source=" << sourceId
        << " | symbol=" << quote.symbol
        << " | ts=" << quote.timestamp
        << " | bid=" << std::fixed << std::setprecision(4) << quote.bid
        << " | offer=" << std::fixed << std::setprecision(4) << quote.offer;
    Logger::instance().log(oss.str());
}