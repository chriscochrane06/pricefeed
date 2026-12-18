# Pricefeed project journal

### Tue 15 Dec 2026
Set up the baseline project "Hello World" with doctest included.
Would have preferred GoogleTest/Mock but from what I read there are issues building that on older Macs - didn't want that headache for this, so went with doctest as it's headers-only. Will lean on AI to help with learning the test syntax.

### Wed 16 Dec 2026
Roughed out a high level design in Design.md and there were a few TBDs/undecideds.
Discussed this with Gemini - basic approach seems sound. Some questions raised and addressed, and the TBDs were resolved. The conversation veered a little bit into technical details some of which is useful.
See the document gemini/Price Feed HLD Review.pdf
[time spent ~1 hour]

### Thu 17 Dec 2026
Sketched out a task list to get the core requirements done - see Tasks.md.
Used Gemini to generate the basic loggr and Cli-handling classes - See gemini/Logging and CLI Design.pdf.
Used Gemini to generate the code for the feed processor (recognising, connecting to and parsing feed files) with a stub class for the quote cache. This was done in two distinct steps so I could keep control of what was being done and perform tests/validate code.
See gemini/Feed setup 1 and 2 Implementation.pdf.
Used Gemini to design and implement the code for the internal quote cache, including handling concurrency, organising data. Added unit tests for updating and querying the cache generally, but not covering concurrency tests yet.

Need to generate a nice set of data feed files, containing some decent volume.

[time spent ~5 hours]

### Fri 18 Dec 2026
Generated some larger data feed files and ran them concurrently, looking for stress.
Monitored the application memory on a long run - appeared be stable.
Implemented the query command.
Updated the design doc and Gemini conversations - getting images added was a headache.

[time spent ~2 hours]
 