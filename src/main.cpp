#include <iostream>
#include "CSVParser.h"
#include "IVSolver.h"
#include "VolumeSurface.h"
#include <algorithm>

int main() {
    std::cout << "Volatility Surface Builder\n";

    double S = 0.0;
    std::ifstream spotFile("../../data/raw/spot.txt");
    if (spotFile >> S) {
        std::cout << "Spot price: " << S << "\n";
    }
    else {
        std::cerr << "Could not read spot.txt — using fallback 284.18\n";
        S = 284.18;
    }
    
    //load market data
    std::string dataPath = "../../data/raw/aapl_options.csv";
    auto rows = CSVParser::load(dataPath);

    if (rows.empty()) {
        std::cerr << "No data loaded. Run scripts/pull_data.py first.\n";
        return 1;
    }

    std::cout << "Loaded " << rows.size() << " rows before moneyness filter\n";
    
    //apply moneyness filter
    rows.erase(
        std::remove_if(rows.begin(), rows.end(), [S](const OptionRow& row) {
            double moneyness = row.strike / S;
            return moneyness < 0.40 || moneyness > 1.60;
            }),
        rows.end()
    );
    std::cout << "Rows after moneyness filter: " << rows.size() << "\n";

    //strip implied vols
    double r = 0.05;
    double q = 0.0;
    

    int solved = 0, failed = 0;
    for (auto& row : rows) {
        double iv = (row.optionType == "call")
            ? IVSolver::solveCall(S, row.strike, r, q, row.T, row.mid)
            : IVSolver::solvePut(S, row.strike, r, q, row.T, row.mid);

        if (iv > 0.0) {
            row.impliedVol = iv;
            solved++;
        }
        else {
            failed++;
        }
    }

    std::cout << "IV solved: " << solved << "  failed: " << failed << "\n";

    //build and export surface
    try {
        VolumeSurface surface(rows);
        surface.exportToCSV("../../data/processed/surface_output.csv");
    }
    catch (const std::exception& e) {
        std::cerr << "Surface build failed: " << e.what() << "\n";
        return 1;
    }

    std::cout << "Done. Run scripts/plot_surface.py to visualise.\n";
}