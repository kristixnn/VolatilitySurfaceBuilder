#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "CSVParser.h"
#include <fstream>
#include <filesystem>

using namespace Catch::Matchers;

// Helper — writes a temp CSV file for testing and returns its path
static std::string writeTempCSV(const std::string& content) {
    std::string path = "test_temp_options.csv";
    std::ofstream f(path);
    f << content;
    return path;
}

static void cleanup() {
    std::filesystem::remove("test_temp_options.csv");
}

// ── Filtering tests ────────────────────────────────────────────────

TEST_CASE("Parser skips rows with zero bid or ask", "[parser][filter]") {
    std::string csv =
        "expiry,optionType,strike,bid,ask,lastPrice,volume,openInterest,mid\n"
        "2026-12-19,call,150,0.00,1.50,1.20,100,500,0.75\n"  // bid = 0 → skip
        "2026-12-19,call,155,1.00,0.00,1.20,100,500,0.50\n"  // ask = 0 → skip
        "2026-12-19,call,160,1.10,1.20,1.15,100,500,1.15\n"; // valid: spread (0.1) < 15% of 1.15

    auto rows = CSVParser::load(writeTempCSV(csv));
    REQUIRE(rows.size() == 1);
    REQUIRE_THAT(rows[0].strike, WithinAbs(160.0, 1e-9));
    cleanup();
}

TEST_CASE("Parser skips rows where mid is below 0.05", "[parser][filter]") {
    std::string csv =
        "expiry,optionType,strike,bid,ask,lastPrice,volume,openInterest,mid\n"
        "2026-12-19,call,200,0.02,0.04,0.03,10,20,0.03\n"    // mid too small → skip
        "2026-12-19,call,150,1.10,1.20,1.15,100,500,1.15\n"; // valid: spread (0.1) < 15% of 1.15

    auto rows = CSVParser::load(writeTempCSV(csv));
    REQUIRE(rows.size() == 1);
    cleanup();
}

TEST_CASE("Parser skips rows with zero volume and zero open interest", "[parser][filter]") {
    std::string csv =
        "expiry,optionType,strike,bid,ask,lastPrice,volume,openInterest,mid\n"
        "2026-12-19,call,150,1.10,1.20,1.15,0,0,1.15\n"      // no activity → skip
        "2026-12-19,call,155,1.10,1.20,1.15,50,200,1.15\n"; // valid

    auto rows = CSVParser::load(writeTempCSV(csv));
    REQUIRE(rows.size() == 1);
    cleanup();
}

TEST_CASE("Parser skips expired options (T <= 0)", "[parser][filter]") {
    std::string csv =
        "expiry,optionType,strike,bid,ask,lastPrice,volume,openInterest,mid\n"
        "2020-01-01,call,150,1.10,1.20,1.15,100,500,1.15\n" // expired → skip
        "2026-12-19,call,155,1.10,1.20,1.15,100,500,1.15\n"; // valid

    auto rows = CSVParser::load(writeTempCSV(csv));
    REQUIRE(rows.size() == 1);
    cleanup();
}

TEST_CASE("Parser handles empty file gracefully", "[parser][edge]") {
    std::string csv = "expiry,optionType,strike,bid,ask,lastPrice,volume,openInterest,mid\n";
    auto rows = CSVParser::load(writeTempCSV(csv));
    REQUIRE(rows.empty());
    cleanup();
}

// ── Parsing correctness ────────────────────────────────────────────

TEST_CASE("Parser reads field values correctly", "[parser][correctness]") {
    std::string csv =
        "expiry,optionType,strike,bid,ask,lastPrice,volume,openInterest,mid\n"
        "2026-12-19,call,150,4.50,4.80,4.60,1200,8500,4.65\n";

    auto rows = CSVParser::load(writeTempCSV(csv));
    REQUIRE(rows.size() == 1);

    const auto& r = rows[0];
    REQUIRE(r.optionType == "call");
    REQUIRE_THAT(r.strike, WithinAbs(150.0, 1e-9));
    REQUIRE_THAT(r.bid, WithinAbs(4.50, 1e-9));
    REQUIRE_THAT(r.ask, WithinAbs(4.80, 1e-9));
    REQUIRE_THAT(r.mid, WithinAbs(4.65, 1e-9));
    REQUIRE(r.volume == 1200);
    REQUIRE(r.openInterest == 8500);
    REQUIRE(r.T > 0.0); // year fraction computed correctly
    cleanup();
}

TEST_CASE("Parser computes T as positive year fraction for future expiry", "[parser][dates]") {
    std::string csv =
        "expiry,optionType,strike,bid,ask,lastPrice,volume,openInterest,mid\n"
        "2027-06-18,call,150,4.50,4.80,4.60,100,500,4.65\n";

    auto rows = CSVParser::load(writeTempCSV(csv));
    REQUIRE(rows.size() == 1);
    REQUIRE(rows[0].T > 0.0);
    REQUIRE(rows[0].T < 5.0); // sanity — shouldn't be decades away
    cleanup();
}