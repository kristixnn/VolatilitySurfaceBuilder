#pragma once
#include <string>

namespace Utils {
    // Converts "2024-01-19" to year fraction from today
    double dateToYearFraction(const std::string& expiryDate);

    // Trim whitespace from a string (CSV cells sometimes have spaces)
    std::string trim(const std::string& s);
}
