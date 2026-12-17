#include "Cli.hpp"

#include <algorithm>
#include <cctype>
#include <istream>
#include <ostream>
#include <sstream>

std::string Cli::trim(std::string_view input) {
    const auto is_space = [](unsigned char ch) {
        return std::isspace(ch) != 0;
    };

    const auto begin = std::find_if_not(input.begin(), input.end(), is_space);
    if (begin == input.end()) {
        return {};
    }

    const auto end = std::find_if_not(input.rbegin(), input.rend(), is_space).base();
    return std::string(begin, end);
}

std::string Cli::to_lower(std::string_view input) {
    std::string result(input);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return result;
}

int Cli::run(std::istream& in, std::ostream& out) {
    std::string line;

    while (true) {
        out << '>' << std::flush;

        if (!std::getline(in, line)) {
            // EOF (e.g., Ctrl+D) behaves identically to `quit`.
            break;
        }

        const std::string trimmed = trim(line);
        if (trimmed.empty()) {
            continue;
        }

        if (handle_line(trimmed, out) == Action::Quit) {
            break;
        }
    }

    return 0;
}

Cli::Action Cli::handle_line(std::string_view line, std::ostream& out) {
    std::istringstream iss{std::string(line)};
    std::string raw_command;
    iss >> raw_command;

    std::string rest;
    std::getline(iss, rest);
    rest = trim(rest);

    const std::string command = to_lower(raw_command);

    if (command == "help") {
        return handle_help(rest, out);
    }
    if (command == "start") {
        return handle_start(rest, out);
    }
    if (command == "stop") {
        return handle_stop(rest, out);
    }
    if (command == "query") {
        return handle_query(rest, out);
    }
    if (command == "quit") {
        return handle_quit(rest, out);
    }

    out << "Unknown command '" << raw_command << "'\n";
    return Action::Continue;
}

Cli::Action Cli::handle_help(const std::string& rest, std::ostream& out) const {
    if (!rest.empty()) {
        out << "Usage: help\n";
        return Action::Continue;
    }

    out << "Available commands:\n"
        << "  help            - Display this help message\n"
        << "  start           - Start consuming market data\n"
        << "  stop            - Stop/pause consuming market data\n"
        << "  query <symbol>  - Display quote info for the given instrument\n"
        << "  quit            - Exit the application\n";
    return Action::Continue;
}

Cli::Action Cli::handle_start(const std::string& rest, std::ostream& out) const {
    if (!rest.empty()) {
        out << "Usage: start\n";
        return Action::Continue;
    }

    out << "Not yet implemented\n";
    return Action::Continue;
}

Cli::Action Cli::handle_stop(const std::string& rest, std::ostream& out) const {
    if (!rest.empty()) {
        out << "Usage: stop\n";
        return Action::Continue;
    }

    out << "Not yet implemented\n";
    return Action::Continue;
}

Cli::Action Cli::handle_query(const std::string& rest, std::ostream& out) const {
    std::istringstream iss{rest};
    std::string symbol;
    std::string extra;

    if (!(iss >> symbol) || (iss >> extra)) {
        out << "Usage: query <symbol>\n";
        return Action::Continue;
    }

    out << "Not yet implemented\n";
    return Action::Continue;
}

Cli::Action Cli::handle_quit(const std::string& rest, std::ostream& out) const {
    if (!rest.empty()) {
        out << "Usage: quit\n";
        return Action::Continue;
    }

    return Action::Quit;
}