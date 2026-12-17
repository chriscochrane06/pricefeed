#include <iostream>
#include "Logger.hpp"
#include "Cli.hpp"

int main(int argc, const char * argv[]) {
    
    // init the logger; ideally path and filename would be configurable, but for now just hardcode it
    if (!Logger::instance().init("log/pricefeed.log")) {
        std::cerr << "Failed to initialize logger." << std::endl;
        return EXIT_FAILURE;
    }

    // run the CLI - returns when the user quits
    Cli cli;
    cli.run(std::cin, std::cout);

    // shutdown everything cleanly
    Logger::instance().shutdown();

    return EXIT_SUCCESS;
}
