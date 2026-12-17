#pragma once

#include <iosfwd>
#include <string>
#include <string_view>

// Forward declarations for later tasks (e.g., feed manager, quotes cache)
// so main() can wire dependencies without bloating Cli.hpp.
class Cli {
public:
    Cli() = default;

    // Runs the interactive command loop reading from `in` and writing to `out`.
    // Returns when `quit` is issued or `in` reaches EOF.
    int run(std::istream& in, std::ostream& out);

private:
    enum class Action {
        Continue,
        Quit
    };

    static std::string trim(std::string_view input);
    static std::string to_lower(std::string_view input);

    Action handle_line(std::string_view line, std::ostream& out);
    Action handle_help(const std::string& rest, std::ostream& out) const;
    Action handle_start(const std::string& rest, std::ostream& out) const;
    Action handle_stop(const std::string& rest, std::ostream& out) const;
    Action handle_query(const std::string& rest, std::ostream& out) const;
    Action handle_quit(const std::string& rest, std::ostream& out) const;
};