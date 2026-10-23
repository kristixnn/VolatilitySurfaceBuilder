#include "CSVParser.h"
#include "Utils.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <ctime>



std::vector<std::string> CSVParser::splitCSV(const std::string& line) {
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, ','))
        tokens.push_back(token);
    return tokens;
}

OptionRow CSVParser::parseRow(const std::string& line,
    const std::vector<std::string>& headers) {
    OptionRow row = {};
    auto tokens = splitCSV(line);
    if (tokens.size() != headers.size()) return row;

    for (int i = 0; i < (int)headers.size(); i++) {
        const std::string& h = headers[i];
        try {
            if (h == "expiry")       row.expiry = tokens[i];
            else if (h == "optionType")   row.optionType = tokens[i];
            else if (h == "strike")       row.strike = std::stod(tokens[i]);
            else if (h == "bid")          row.bid = std::stod(tokens[i]);
            else if (h == "ask")          row.ask = std::stod(tokens[i]);
            else if (h == "mid")          row.mid = std::stod(tokens[i]);
            else if (h == "lastPrice")    row.lastPrice = std::stod(tokens[i]);
            else if (h == "volume")       row.volume = std::stoi(tokens[i]);
            else if (h == "openInterest") row.openInterest = std::stoi(tokens[i]);
        }
        catch (...) {
            
        }
    }

    row.T = Utils::dateToYearFraction(row.expiry);
    return row;
}

/*
bool CSVParser::shouldSkip(const OptionRow& row) {
    //double moneyness = row.strike / row.spot;
    //if (moneyness < 0.70 || moneyness>1.30)                return true;
    if (row.bid <= 0.0 || row.ask <= 0.0)               return true;
    if (row.mid < 0.05)                                  return true;
    if (row.T < 0.0)                                    return true; // expired
    if (row.volume == 0 && row.openInterest == 0)        return true;
    if ((row.ask - row.bid) > 0.30 * row.mid)            return true; // wide spread
    return false;
}
*/
bool CSVParser::shouldSkip(const OptionRow& row) {
    if (row.mid <= 0.0)                                  return true;
    if (row.T < 0.0)                                    return true; // expired

    // If volume/openInterest requirements are dropping your rows, comment this out:
    // if (row.volume == 0 && row.openInterest == 0)     return true; 

    return false;
}
std::vector<OptionRow> CSVParser::load(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "CSVParser: cannot open " << filepath << "\n";
        return {};
    }

    std::string headerLine;
    std::getline(file, headerLine);
    auto headers = splitCSV(headerLine);

    std::vector<OptionRow> rows;
    std::string line;
    int skipped = 0;

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        OptionRow row = parseRow(line, headers);
        if (shouldSkip(row)) { skipped++; continue; }
        rows.push_back(row);
    }

    std::cout << "CSVParser: loaded " << rows.size()
        << " rows, skipped " << skipped << "\n";
    return rows;
}