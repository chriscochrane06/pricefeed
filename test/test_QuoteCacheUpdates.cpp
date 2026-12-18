#include "doctest/doctest.h"

#include "QuoteCache.hpp"

#include <cmath>
#include <limits>
#include <string>

namespace {

Quote makeQuote(const std::string& symbol,
                double bid,
                double offer,
                const std::string& timestamp = "20261217-12:00:00.000") {
    Quote q;
    q.symbol = symbol;
    q.bid = bid;
    q.offer = offer;
    q.timestamp = timestamp;
    return q;
}

} // namespace

TEST_CASE("QuoteCache starts empty and returns empty query results for unknown symbols") {
    QuoteCache cache(4);

    CHECK(cache.empty());
    CHECK(cache.symbolCount() == 0);
    CHECK(cache.sourceCount("EURUSD") == 0);
    CHECK(cache.quotesForSymbol("EURUSD").empty());

    const PriceQueryResult res = cache.query("EURUSD");
    CHECK_FALSE(res.best_bid.has_value());
    CHECK_FALSE(res.best_offer.has_value());
}

TEST_CASE("QuoteCache adds a single quote and computes best bid and offer") {
    QuoteCache cache(4);

    const bool updated = cache.update("FEED_A", makeQuote("EURUSD", 1.0850, 1.0855, "20261217-10:00:00.100"));
    REQUIRE(updated);

    CHECK_FALSE(cache.empty());
    CHECK(cache.symbolCount() == 1);
    CHECK(cache.sourceCount("EURUSD") == 1);

    const PriceQueryResult res = cache.query("EURUSD");
    REQUIRE(res.best_bid.has_value());
    CHECK(res.best_bid->sourceId == "FEED_A");
    CHECK(res.best_bid->quote.symbol == "EURUSD");
    CHECK(res.best_bid->quote.bid == doctest::Approx(1.0850));
    CHECK(res.best_bid->quote.offer == doctest::Approx(1.0855));
    CHECK(res.best_bid->quote.timestamp == "20261217-10:00:00.100");

    REQUIRE(res.best_offer.has_value());
    CHECK(res.best_offer->sourceId == "FEED_A");
    CHECK(res.best_offer->quote.offer == doctest::Approx(1.0855));
}

TEST_CASE("QuoteCache replaces existing quote for same symbol and source without duplicating") {
    QuoteCache cache(4);

    // Initial quote sets highest bid (1.1000) and lowest offer (1.1010)
    REQUIRE(cache.update("FEED_A", makeQuote("EURUSD", 1.1000, 1.1010, "20261217-10:00:01.000")));
    // Replacement from the same source worsens both bid and offer
    REQUIRE(cache.update("FEED_A", makeQuote("EURUSD", 1.0920, 1.0980, "20261217-10:00:02.000")));

    CHECK(cache.symbolCount() == 1);
    CHECK(cache.sourceCount("EURUSD") == 1);

    const auto quotes = cache.quotesForSymbol("EURUSD");
    REQUIRE(quotes.size() == 1);
    CHECK(quotes[0].sourceId == "FEED_A");
    CHECK(quotes[0].quote.bid == doctest::Approx(1.0920));
    CHECK(quotes[0].quote.offer == doctest::Approx(1.0980));
    CHECK(quotes[0].quote.timestamp == "20261217-10:00:02.000");

    const PriceQueryResult res = cache.query("EURUSD");
    REQUIRE(res.best_bid.has_value());
    CHECK(res.best_bid->sourceId == "FEED_A");
    CHECK(res.best_bid->quote.bid == doctest::Approx(1.0920));

    REQUIRE(res.best_offer.has_value());
    CHECK(res.best_offer->sourceId == "FEED_A");
    CHECK(res.best_offer->quote.offer == doctest::Approx(1.0980));
}

TEST_CASE("QuoteCache aggregates best bid and offer independently across multiple sources") {
    QuoteCache cache(4);

    REQUIRE(cache.update("FEED_1", makeQuote("GBPUSD", 1.2700, 1.2740)));
    REQUIRE(cache.update("FEED_2", makeQuote("GBPUSD", 1.2725, 1.2735))); // best bid
    REQUIRE(cache.update("FEED_3", makeQuote("GBPUSD", 1.2690, 1.2715))); // best offer

    CHECK(cache.sourceCount("GBPUSD") == 3);

    const PriceQueryResult res = cache.query("GBPUSD");
    REQUIRE(res.best_bid.has_value());
    CHECK(res.best_bid->sourceId == "FEED_2");
    CHECK(res.best_bid->quote.bid == doctest::Approx(1.2725));

    REQUIRE(res.best_offer.has_value());
    CHECK(res.best_offer->sourceId == "FEED_3");
    CHECK(res.best_offer->quote.offer == doctest::Approx(1.2715));
}

TEST_CASE("QuoteCache breaks best bid and best offer ties in favour of earliest seen quote") {
    QuoteCache cache(4);

    // FEED_1 arrives first with bid 100.50 and offer 101.25
    REQUIRE(cache.update("FEED_1", makeQuote("USDJPY", 100.50, 101.25, "20261217-11:00:00.001")));
    // FEED_2 ties both bid and offer
    REQUIRE(cache.update("FEED_2", makeQuote("USDJPY", 100.50, 101.25, "20261217-11:00:00.002")));
    // FEED_3 also ties both bid and offer
    REQUIRE(cache.update("FEED_3", makeQuote("USDJPY", 100.50, 101.25, "20261217-11:00:00.003")));

    const PriceQueryResult res = cache.query("USDJPY");
    REQUIRE(res.best_bid.has_value());
    CHECK(res.best_bid->sourceId == "FEED_1");
    CHECK(res.best_bid->quote.timestamp == "20261217-11:00:00.001");

    REQUIRE(res.best_offer.has_value());
    CHECK(res.best_offer->sourceId == "FEED_1");
    CHECK(res.best_offer->quote.timestamp == "20261217-11:00:00.001");
}

TEST_CASE("QuoteCache isolates updates across multiple symbols") {
    QuoteCache cache(2);

    REQUIRE(cache.update("FEED_A", makeQuote("EURUSD", 1.0800, 1.0810)));
    REQUIRE(cache.update("FEED_B", makeQuote("USDCHF", 0.8800, 0.8820)));

    CHECK(cache.symbolCount() == 2);
    CHECK(cache.sourceCount("EURUSD") == 1);
    CHECK(cache.sourceCount("USDCHF") == 1);

    const PriceQueryResult eurRes = cache.query("EURUSD");
    REQUIRE(eurRes.best_bid.has_value());
    CHECK(eurRes.best_bid->sourceId == "FEED_A");
    CHECK(eurRes.best_bid->quote.bid == doctest::Approx(1.0800));

    const PriceQueryResult chfRes = cache.query("USDCHF");
    REQUIRE(chfRes.best_offer.has_value());
    CHECK(chfRes.best_offer->sourceId == "FEED_B");
    CHECK(chfRes.best_offer->quote.offer == doctest::Approx(0.8820));
}

TEST_CASE("QuoteCache rejects invalid updates and leaves cache untouched") {
    QuoteCache cache(4);

    // Seed one valid quote so we can verify an invalid replacement leaves it intact
    REQUIRE(cache.update("FEED_A", makeQuote("EURUSD", 1.0850, 1.0860, "20261217-12:00:00.000")));

    // Empty sourceId or symbol
    CHECK_FALSE(cache.update("", makeQuote("EURUSD", 1.0900, 1.0910)));
    CHECK_FALSE(cache.update("FEED_B", makeQuote("", 1.0900, 1.0910)));

    // Zero or negative prices
    CHECK_FALSE(cache.update("FEED_B", makeQuote("EURUSD", 0.0, 1.0910)));
    CHECK_FALSE(cache.update("FEED_B", makeQuote("EURUSD", -1.0500, 1.0910)));
    CHECK_FALSE(cache.update("FEED_B", makeQuote("EURUSD", 1.0900, 0.0)));
    CHECK_FALSE(cache.update("FEED_B", makeQuote("EURUSD", 1.0900, -1.0910)));

    // Invalid replacement for an existing (symbol, sourceId) pair
    CHECK_FALSE(cache.update("FEED_A", makeQuote("EURUSD", -0.5000, 1.0910)));

    // Non-finite prices (NaN / Inf)
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();
    CHECK_FALSE(cache.update("FEED_B", makeQuote("EURUSD", nanVal, 1.0910)));
    CHECK_FALSE(cache.update("FEED_B", makeQuote("EURUSD", 1.0900, infVal)));

    // Cache should still have only EURUSD from FEED_A with its original values
    CHECK(cache.symbolCount() == 1);
    CHECK(cache.sourceCount("EURUSD") == 1);
    CHECK(cache.sourceCount("FEED_B") == 0);

    const PriceQueryResult res = cache.query("EURUSD");
    REQUIRE(res.best_bid.has_value());
    CHECK(res.best_bid->sourceId == "FEED_A");
    CHECK(res.best_bid->quote.bid == doctest::Approx(1.0850));
    CHECK(res.best_bid->quote.timestamp == "20261217-12:00:00.000");

    REQUIRE(res.best_offer.has_value());
    CHECK(res.best_offer->sourceId == "FEED_A");
    CHECK(res.best_offer->quote.offer == doctest::Approx(1.0860));
}

TEST_CASE("QuoteCache handles rvalue Quote updates via move overload") {
    QuoteCache cache(4);

    Quote q = makeQuote("AUDUSD", 0.6610, 0.6615, "20261217-12:05:00.000");
    const bool updated = cache.update("FEED_MOVE", std::move(q));
    REQUIRE(updated);

    const PriceQueryResult res = cache.query("AUDUSD");
    REQUIRE(res.best_bid.has_value());
    CHECK(res.best_bid->sourceId == "FEED_MOVE");
    CHECK(res.best_bid->quote.bid == doctest::Approx(0.6610));
    CHECK(res.best_bid->quote.offer == doctest::Approx(0.6615));
}