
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
## Data feeds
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
Either:
  1. producer/consumer - data threads normalise quotes onto a queue, and a separate thread consumes the queue and makes updates to the cache.
  2. direct access - data threads normalise quotes and update the cache directly.

(1) means that only one thread will ever be updating the cache at once = less contention, but there is a queue in the way which means there may be some lag in updating quotes, especially if one data feed is particularly busy and adds a lot of items ot the queue, it might delay a quote from another less chatty feed (perhaps for an instrument that isn't updated very often).
(2) means that multiple threads are updating the cache at once, which may mean more contention on the cache but quotes are updated more quickly. Would likely need more fine-grained/elaborate locking here as compared to (1).

## Quotes Cache
- Maintain an internal cache/database of received price quotes, indexed by instrument symbol.
- Given an instrument symbol, add a newly received quote, which will either create a new quote or update an existing one.
- Given an instrument symbol, return all the associated quotes.
- The calcuation of the 'best quote' for a given instrument will be done upon request, there's no need to calculate with each quote update for instruments the user may never interrogate.

## CLI
* The main application thread will provide a CLI offering a handful of commands such as:
  - start - start consuming data
  - stop - stop/pause consumption
  - query <symbol> - retrieve the quote info associated with the given instrument by interrogating the cache
  - help, quit

## Other
* Basic logging to be included from the beginning:
  - can be tailed during a long test run, and reviewed when a test run finishes.
  - it's often difficult to retrofit decent logging

