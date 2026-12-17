# Tasks
### Logging
Set up a simple logging module to support writing to a single log file.
Threre will only be one logger for the whole application.

### CLI
Set up a simple CLI handler.
Implement the quit and help commands.

### Feed setup 1
Upon application startup scans the feed directory for files with a ".feed" suffix - these are the data feed files.
- opens each feed file for reading
- failure to open a feed file (e.g. permissions issues, the feed directory is not found) logs an error to the log file and to the console
- logs messages indicating what potential feed files it has found, and which ones it could/could not open
- also writes to the console which feed files have been successfully opened
- does not start consuming the data

### Feed setup 2
Implement the first iteration of the quote cache:
- supports a single 'update' method for receiving a quote
- the method merely logs the fact it has received the quote
Support a "start" command that:
- creates a worker thread for each feed which implements a 'consumer'
- consumes messages from the feed, adhering to timestamp offsets

### Cache implementation
Implement the full quote cache, along with locking, updates, etc.

### Query implementation
Implement the "query" command.
- retrieve instrument quote info from the cache
- calculate the best bid and offer prices
- display to the console


