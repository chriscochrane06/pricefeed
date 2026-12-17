#include <iostream>
#include "Logger.hpp"
#include "Cli.hpp"
#include "PriceFeedScanner.hpp"

int main(int argc, const char * argv[]) {
    
    // init the logger; ideally path and filename would be configurable, but for now just hardcode it
    if (!Logger::instance().init("log/pricefeed.log")) {
        std::cerr << "Failed to initialize logger." << std::endl;
        return EXIT_FAILURE;
    }

    // scan for price feed files in the "feeds" directory
    PriceFeedScanner scanner;
    auto feeds = scanner.scan("feeds");
    if (feeds.empty()) {
        Logger::instance().log("WARN: No price feeds found in 'feeds' directory.");
    } else {
        Logger::instance().log("INFO: Found " + std::to_string(feeds.size()) + " price feeds.");
    }

    // run the CLI - returns when the user quits
    Cli cli;
    cli.specify_feeds(std::move(feeds));
    cli.run(std::cin, std::cout);

    // shutdown everything cleanly
    Logger::instance().shutdown();

    return EXIT_SUCCESS;
}
