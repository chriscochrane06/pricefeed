#pragma once

#include <string>

struct Quote {
    std::string timestamp; // Formatted as YYYYMMDD-hh:mm:ss.sss
    std::string symbol;
    double bid{0.0};
    double offer{0.0};
};
