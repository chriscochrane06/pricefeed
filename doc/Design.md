
# Assignment
Design and implement a small C++ application that receives simulated market data updates from multiple independent sources, maintains the latest valid quote for each source and instrument, and provides an aggregated view for downstream consumers. No prior financial market knowledge is required.
Each update must contain a source identifier, instrument identifier, bid price, offer price and timestamp. The best bid is the highest valid bid across sources; the best offer is the lowest valid offer across sources for the same instrument.

## Core requirements
- Support multiple simulated sources and instruments, with updates arriving concurrently.
- Maintain the latest valid quote for each source and instrument and calculate the best bid and best offer for each instrument.
- Provide a mechanism for consumers to access the aggregated view.
- Apply basic input validation and document the rules and assumptions used.
- Ensure thread safety, appropriate resource management and clean application shutdown.
- Provide automated tests covering core functionality and relevant edge cases.
## Scope boundaries
Sources may be simulated within the application. External network connectivity, databases, graphical interfaces and production deployment infrastructure are not required. Use synthetic data only.

# High Level Design
### Data feeds
- Use text files as the source of the data sources - one file per data source. The name of the file defines the source ID. All data feed files to reside in the same directory.
  - Need to generate these, perhaps a short helper app?
- The text files will provide one quote per line, with each quote consisting of:
  - instrument symbol ID as a text string
  - Bid and offer prices formatted as positive decimal numbers to 4 decimal places.
  - Timestamp will be an integer specifying a time offset from the start of the feed, expressed in milliseconds.
    - The first timestamp is not necessarily 0; it specifies the offset from the time at which the application starts consumption of the feed.
- blank lines, quote messages that are invalid or are malformed (i.e. do not adhere to the above rules) will be ignored and will not affect already-cached quote data.
- Each data feed transmits messages into the application at the rate defined in the data file i.e. following the intervals of the timestamps.
- Assume that all quotes in the data feed occur in-order; there is no need to detect/handle out-of-sequence quotes, quotes present in the data files will be processed in the order they occur.
- when a data file has been completely process to the end the feed is closed. It is not expected to monitor the file and process new quotes as they appear.
- stopping a feed and then resuming it continues processing from the next message, there is no need to skip over messages for the duration for which the feed was stopped.
- Each data source is served by a thread that propagates price quotes into the application.
- Threads have direct access to the core cache and make call methods to make updates.

### Quotes Cache
- Maintain an internal cache/database of received price quotes, indexed by instrument symbol.
- Given an instrument symbol, add a newly received quote, which will either create a new quote or update an existing one.
- Given an instrument symbol, return the quotes that offer the best bid and offer price (might be different quotes for each).
- The calcuation of the 'best quote' for a given instrument will be done upon request, there's no need to calculate with each quote update for instruments the user may never interrorgate.
- allow concurrent access for updates and querying

### CLI
* The main application thread will provide a CLI offering a handful of commands such as:
  - start - start consuming data
  - stop - stop/pause consumption
  - query <symbol> - retrieve the quote info associated with the given instrument by interrogating the cache
  - help, quit

### Other
* Basic logging to be included from the beginning:
  - as simple as possible
  - can be tailed during a long test run, and reviewed when a test run finishes.
  - it's often difficult to retrofit decent logging

### Summary
<img src="./pic/hld.jpg" alt="drawing" width="400"/>



# Detailed Design
### Price feed detection
The application scans a specified directory (hard-coded, maybe make this configurable) and finds all files with a suffix of ".feed".
The stem name of discovered files specifies the source name.
For each discovered feed a PriceFeed object is created, which is a thin class to represent the file.

### Price feed concurrency
When consumpion is started (via the 'start' command) a thread is spawned for each price feed. A PriceFeedProcessor is the object assigned to and invoked by each thread via operator().
The processor is responsible for:
- pulling lines from the PriceFeed
- parsing and validation
- handling the pacing of the price feed quotes flow
- making updates to the central quotes cache
- reacting to the stop and start commands (i.e pausing and resuming)

### Quote Cache
The QuoteCache class is the core of the application, storing the latest received quotes for each instrument and source.

#### Structure
The main cache is an unordered map keyed by instrument symbol, with the value being a vector of quotes, one for each originating source.

<img src="./pic/cache_structure.jpg" alt="drawing" width="400"/>

#### Concurrency
The cache employs a pool of mutexes for locking 'shards' of instruments, whereby a lock from the pool is selected by hashing the instrument symbol. This provides an intermediate solution between a single lock for the entire cache (too coarse) and a lock per instrument (mutex overhead) for large amounts of symbols. This means that there may be contention for any given instrument but hopefully the hashing gives an even spread/chance of that happening across the cache.

<img src="./pic/lock_shards.jpg" alt="drawing" width="400"/>


### Making updates
The cache provides an update() method to make an update to the cache, either adding a new quote or updating an existing one.
- validate the quote
- select the lock for the symbol and apply it
- if the symbol doesn't already exist in the cache, create it with the new single quote.
- if the symbol already exists, either add or update the symbol's quote list.
- lock release


#### Retrieving quote data
The cache provides a query() method for retrieving the quotes that have the best bid and offer prices for a given instrument symbol. It return a PriceQueryResult structure containing the discovered quotes for each price.
- select the lock for the symbol and apply it
- if the symbol is not in the cache the query result is "empty" quotes.
- if the symbol is in the cache, process the list of constituent quotes to discover the best prices
- lock release

### CLI
The Cli class implements a simple CLI supporting some commands.
The CLI has references to the PriceFeedProcessors and the QuoteCache.
The processors are called when starting and stopping the feeds.
The cache is called when querying for a quote.

### Summary
<img src="./pic/detail_design.jpg" alt="drawing" width="500"/>
