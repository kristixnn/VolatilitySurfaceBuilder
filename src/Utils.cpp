#include "Utils.h"
#include <sstream>
#include <iomanip>
#include <ctime>
#include <algorithm>

namespace Utils {

    double dateToYearFraction(const std::string& expiryDate) {
        if (expiryDate.empty()) return -1.0;

        std::tm expiry = {};
        std::istringstream ss(trim(expiryDate));
        ss >> std::get_time(&expiry, "%Y-%m-%d");
        if (ss.fail()) return -1.0;

        expiry.tm_hour = 16; // market close
        expiry.tm_isdst = -1;

        std::time_t now = std::time(nullptr);
        std::time_t exp = std::mktime(&expiry);

        double seconds = std::difftime(exp, now);
        if (seconds <= 0) return -1.0; // already expired

        return seconds / (365.25 * 24.0 * 3600.0);
    }

    std::string trim(const std::string& s) {
        auto start = s.begin();
        while (start != s.end() && std::isspace(*start)) start++;
        auto end = s.end();
        while (end != start && std::isspace(*(end - 1))) end--;
        return std::string(start, end);
    }

} 