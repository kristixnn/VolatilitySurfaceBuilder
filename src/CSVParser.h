#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>


struct OptionRow {
    std::string expiry;
    std::string optionType;
    double spot = 0;
    double strike = 0;
    double bid = 0;
    double ask = 0;
    double mid = 0;
    double lastPrice = 0;
    int    volume = 0;
    int    openInterest = 0;
    double T = 0;
    double impliedVol = -1.0;  

};
class CSVParser {
public:
	static std::vector<OptionRow> load(const std::string& filepath);
	
	

private:
	static bool shouldSkip(const OptionRow& row);
	static OptionRow parseRow(const std::string& line,
		const std::vector<std::string>& headers);
	static std::vector<std::string> splitCSV(const std::string& line);

};
