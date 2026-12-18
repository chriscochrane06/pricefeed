# pricefeed
Job application project for ICAP developer role.

# Repo structure
|directory|Notes|
|---|---|
|doc|Documentation, notes, designs, AI conversations, etc.|
|feeds|Some example feed data files|
|lib|Third-party libraries required by the project|
|log|Placeholder - application log is generated here|
|src|Application sources and headers|
|test|Unit testing sources|

# Development
Developed on (an admittedly old) Macbook Pro 2018 Mac OS 12.7.6.

```
> clang++ -v

Apple clang version 13.1.6 (clang-1316.0.21.2.5)
Target: x86_64-apple-darwin21.6.0
Thread model: posix
```

The application is an entirely as a self-contained project.
The only third-party dependency is on the `doctest` library that is used for unit testing. It is a headers-only library and is provided within the `lib` directory.


# Building
The following builds are defined in the makefile and can be invoked with `make`.

|Command|Builds...|
|----|----|
|release|Release build|
|debug|For debugging|
|test|Unit tests|
|test-debug|For debugging unit tests|
|clean|Deletes all binaries and build object files|

Binaries are placed into the `bin` directory.

# Running
Having built the binary it should be run from the project root directory. This is purely because the locations of the feeds and logs are hard-coded into the application.

```
> ./bin/pricefeed
```

The application has a CLI that presents the user with a '> ' prompt. The following commands are available:
|Command|Operation|
|----|----|
|start|Starts or resumes consuming all detected price feeds|
|stop|Pauses consumption of all feeds|
|query|Displays the best bid and offer quotes for the given instrument symbol|
|quit|Exit the application|
|help|Command list|

## Feed files
At startup the application scans the `feeds` directory for feed files, which have a suffix of ".feed".
A feed file is a pipe-delimited data file where each line describes a single price quote. The format of a valid quote is:

`time offset|symbol|bid|offer`

where

|Field|Description|
|----|----|
|time offset|A positive integer that is the time-offset of the quote from the time the feed is started|
|symbol|A non-empty string describing the instrument symbol|
|bid|Bid price, expressed as a decimal number to 4 decimal places|
|bid|Offer price, expressed as a decimal number to 4 decimal places|

Quote messages that do not adhere this format are ignored.

The repo includes some compressed archive file that, when expanded, yield some example price feed files for consumption by the application.

## Logging
The application generates a simple log file in the `log` directory. Restarting the application appends to an existing log file rather than replacing it.

The application is quite chatty so it can be useful to tail the logfile in a separate shell to see what's going on.
```
> tail -f log/pricefeed.log
```

