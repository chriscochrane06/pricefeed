#include "QuoteCache.hpp"

#include "Logger.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <iomanip>
#include <sstream>
#include <thread>
#include <utility>

namespace {

void logReceivedQuote(const std::string& sourceId, const Quote& quote) {
    std::ostringstream oss;
    oss << "INFO: Quote received | source=" << sourceId
        << " | symbol=" << quote.symbol
        << " | ts=" << quote.timestamp
        << " | bid=" << std::fixed << std::setprecision(4) << quote.bid
        << " | offer=" << std::fixed << std::setprecision(4) << quote.offer;
    Logger::instance().log(oss.str());
}

} // namespace

QuoteCache::QuoteCache(std::size_t numShards)
    : shards_(numShards == 0 ? 1 : numShards) {}

std::size_t QuoteCache::defaultShardCount() {
    const unsigned int hw = std::thread::hardware_concurrency();
    return hw == 0 ? 4 : static_cast<std::size_t>(hw);
}

bool QuoteCache::isValidQuote(const std::string& sourceId, const Quote& quote) {
    if (sourceId.empty() || quote.symbol.empty()) {
        return false;
    }
    if (!std::isfinite(quote.bid) || !std::isfinite(quote.offer)) {
        return false;
    }
    if (!(quote.bid > 0.0) || !(quote.offer > 0.0)) {
        return false;
    }
    return true;
}

std::size_t QuoteCache::shardIndex(const std::string& symbol) const noexcept {
    return std::hash<std::string>{}(symbol) % shards_.size();
}

template <typename QuoteArg>
bool QuoteCache::updateImpl(const std::string& sourceId, QuoteArg&& quoteArg) {
    if (!isValidQuote(sourceId, quoteArg)) {
        return false;
    }

    logReceivedQuote(sourceId, quoteArg);

    const std::string symbolCopy = quoteArg.symbol;
    Shard& shard = shards_[shardIndex(symbolCopy)];
    std::lock_guard<std::mutex> lock(shard.mutex);

    auto& symbolEntries = shard.quotesBySymbol[symbolCopy];
    auto existing = std::find_if(symbolEntries.begin(), symbolEntries.end(),
                                 [&sourceId](const SourceQuoteEntry& entry) {
                                     return entry.sourceId == sourceId;
                                 });

    if (existing != symbolEntries.end()) {
        existing->quote = std::forward<QuoteArg>(quoteArg);
    } else {
        symbolEntries.push_back(SourceQuoteEntry{sourceId, std::forward<QuoteArg>(quoteArg)});
    }

    return true;
}

bool QuoteCache::update(const std::string& sourceId, const Quote& quote) {
    return updateImpl(sourceId, quote);
}

bool QuoteCache::update(const std::string& sourceId, Quote&& quote) {
    return updateImpl(sourceId, std::move(quote));
}

PriceQueryResult QuoteCache::query(const std::string& symbol) const {
    PriceQueryResult result;
    if (symbol.empty()) {
        return result;
    }

    const Shard& shard = shards_[shardIndex(symbol)];
    std::lock_guard<std::mutex> lock(shard.mutex);

    const auto it = shard.quotesBySymbol.find(symbol);
    if (it == shard.quotesBySymbol.end() || it->second.empty()) {
        return result;
    }

    for (const auto& entry : it->second) {
        if (!isValidQuote(entry.sourceId, entry.quote)) {
            continue;
        }

        if (!result.best_bid.has_value() || entry.quote.bid > result.best_bid->quote.bid) {
            result.best_bid = PriceQueryQuote{entry.sourceId, entry.quote};
        }

        if (!result.best_offer.has_value() || entry.quote.offer < result.best_offer->quote.offer) {
            result.best_offer = PriceQueryQuote{entry.sourceId, entry.quote};
        }
    }

    return result;
}

std::vector<PriceQueryQuote> QuoteCache::quotesForSymbol(const std::string& symbol) const {
    std::vector<PriceQueryQuote> out;
    if (symbol.empty()) {
        return out;
    }

    const Shard& shard = shards_[shardIndex(symbol)];
    std::lock_guard<std::mutex> lock(shard.mutex);

    const auto it = shard.quotesBySymbol.find(symbol);
    if (it == shard.quotesBySymbol.end()) {
        return out;
    }

    out.reserve(it->second.size());
    for (const auto& entry : it->second) {
        out.push_back(PriceQueryQuote{entry.sourceId, entry.quote});
    }
    return out;
}

std::size_t QuoteCache::sourceCount(const std::string& symbol) const {
    if (symbol.empty()) {
        return 0;
    }

    const Shard& shard = shards_[shardIndex(symbol)];
    std::lock_guard<std::mutex> lock(shard.mutex);

    const auto it = shard.quotesBySymbol.find(symbol);
    if (it == shard.quotesBySymbol.end()) {
        return 0;
    }
    return it->second.size();
}

std::size_t QuoteCache::symbolCount() const {
    std::size_t total = 0;
    for (const auto& shard : shards_) {
        std::lock_guard<std::mutex> lock(shard.mutex);
        total += shard.quotesBySymbol.size();
    }
    return total;
}

bool QuoteCache::empty() const {
    return symbolCount() == 0;
}
