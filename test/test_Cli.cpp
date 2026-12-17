#include "doctest/doctest.h"

#include "Cli.hpp"

#include <sstream>
#include <string>

TEST_CASE("Cli help and quit commands") {
    Cli cli;
    std::istringstream in("  HELP  \nquit\n");
    std::ostringstream out;

    const int rc = cli.run(in, out);

    CHECK(rc == 0);
    const std::string output = out.str();
    CHECK(output.find("Available commands:") != std::string::npos);
    CHECK(output.find("help") != std::string::npos);
    CHECK(output.find("start") != std::string::npos);
    CHECK(output.find("stop") != std::string::npos);
    CHECK(output.find("query <symbol>") != std::string::npos);
    CHECK(output.find("quit") != std::string::npos);
}

TEST_CASE("Cli validates arguments for start, stop, and query") {
    Cli cli;
    std::istringstream in(
        "start now\n"
        "stop all\n"
        "query\n"
        "query EURUSD GBPUSD\n"
        "quit\n"
    );
    std::ostringstream out;

    const int rc = cli.run(in, out);

    CHECK(rc == 0);
    const std::string output = out.str();
    CHECK(output.find("Usage: start") != std::string::npos);
    CHECK(output.find("Usage: stop") != std::string::npos);
    CHECK(output.find("Usage: query <symbol>") != std::string::npos);
    CHECK(output.find("Not yet implemented") == std::string::npos);
}

TEST_CASE("Cli handles blank lines, case insensitivity, unknown commands, and extra args") {
    Cli cli;
    std::istringstream in(
        "\n"
        "   \t  \n"
        "FoObAr\n"
        "help extra\n"
        "QuIt now\n"
        "qUiT\n"
    );
    std::ostringstream out;

    const int rc = cli.run(in, out);

    CHECK(rc == 0);
    const std::string output = out.str();
    CHECK(output.find("Unknown command 'FoObAr'") != std::string::npos);
    CHECK(output.find("Usage: help") != std::string::npos);
    CHECK(output.find("Usage: quit") != std::string::npos);
}

TEST_CASE("Cli exits cleanly on EOF") {
    Cli cli;
    std::istringstream in("help\n");
    std::ostringstream out;

    const int rc = cli.run(in, out);

    CHECK(rc == 0);
    CHECK(out.str().find("Available commands:") != std::string::npos);
}