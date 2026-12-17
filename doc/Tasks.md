# Tasks
### Logging
Set up a simple logging module to support writing to a single log file.
Threre will only be one logger for the whole application.

### CLI
Set up a simple CLI handler.
Implement the quit and help commands.

### Feed setup 1
Support a "connect" command that:
- scans the feed directory for files with a ".feed" suffix - these are the data feed files.
- does not start consuming the data

### Feed setup 2
Implement the first iteration of the quote cache
- supports a single 'update' method for receiving a quote
- the method. merely logs the fact it has received the quote
Support a "start" command that:
- creates a worker thread for each feed
- consumes messages from the feed, adhering to timestamp offsets

### Cache implementation
Implement the full quote cache, along with locking, updates, etc.

### Query implementation
Implement the "query" command.
- retrieve instrument quote info from the cache
- calculate the best bid and offer prices
- display to the console


