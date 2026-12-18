#pragma once

#include "PriceQueryResult.hpp"
#include "Quote.hpp"

#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class QuoteCache {
public:
    explicit QuoteCache(std::size_t numShards = defaultShardCount());

    QuoteCache(const QuoteCache&) = delete;
    QuoteCache& operator=(const QuoteCache&) = delete;
    QuoteCache(QuoteCache&&) = delete;
    QuoteCache& operator=(QuoteCache&&) = delete;

    bool update(const std::string& sourceId, const Quote& quote);
    bool update(const std::string& sourceId, Quote&& quote);

    PriceQueryResult query(const std::string& symbol) const;

    // Read-only helpers useful for inspection and unit testing
    std::vector<PriceQueryQuote> quotesForSymbol(const std::string& symbol) const;
    std::size_t sourceCount(const std::string& symbol) const;
    std::size_t symbolCount() const;
    bool empty() const;

private:
    struct SourceQuoteEntry {
        std::string sourceId;
        Quote quote;
    };

    struct Shard {
        mutable std::mutex mutex;
        std::unordered_map<std::string, std::vector<SourceQuoteEntry>> quotesBySymbol;
    };

    static std::size_t defaultShardCount();
    static bool isValidQuote(const std::string& sourceId, const Quote& quote);

    std::size_t shardIndex(const std::string& symbol) const noexcept;

    template <typename QuoteArg>
    bool updateImpl(const std::string& sourceId, QuoteArg&& quoteArg);

    std::vector<Shard> shards_;
};
