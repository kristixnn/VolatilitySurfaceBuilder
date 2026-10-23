#include "VolumeSurface.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <map>
#include <stdexcept>
#include <numeric>
#include <filesystem>

VolumeSurface::VolumeSurface(const std::vector<OptionRow>& rows) {
	if (rows.empty())
	{
		throw std::invalid_argument("VolSurface: no rows provided");
	}
	buildSlices(rows);
}

void VolumeSurface::buildSlices(const std::vector<OptionRow>& rows) {
    // Group rows by expiry string → map of T → {strikes, vols}
    std::map<double, std::pair<std::vector<double>,
        std::vector<double>>> grouped;

    for (const auto& row : rows) {
        if (row.impliedVol <= 0.0) continue;    
        if (row.impliedVol > 2.0)  continue;    
        grouped[row.T].first.push_back(row.strike);
        grouped[row.T].second.push_back(row.impliedVol);
    }

    for (auto& entry : grouped) {
        double T = entry.first;             
        auto& strikes = entry.second.first; 
        auto& vols = entry.second.second;   

        
        std::vector<int> idx(strikes.size());
        std::iota(idx.begin(), idx.end(), 0);
        std::sort(idx.begin(), idx.end(),
            [&](int a, int b) { return strikes[a] < strikes[b]; });

        std::vector<double> sortedK, sortedV;
        for (int i : idx) {
            sortedK.push_back(strikes[i]);
            sortedV.push_back(vols[i]);
        }

        
        if (sortedK.size() < 2) continue;

        ExpirySlice slice;
        slice.T = T;
        slice.strikes = sortedK;
        slice.vols = sortedV;

        try {
            slice.spline = new CubicSpline(sortedK, sortedV);
        }
        catch (const std::exception& e) {
            std::cerr << "Spline failed for T=" << T << ": " << e.what() << "\n";
            continue;
        }

        slices_.push_back(std::move(slice));
    }

    if (slices_.empty())
        throw std::runtime_error("VolSurface: no valid slices built");
    
    minExpiry_ = slices_.front().T;
    maxExpiry_ = slices_.back().T;

    for (const auto& s : slices_) {
        minStrike_ = std::min(minStrike_ == 0 ? s.strikes.front()
            : minStrike_,
            s.strikes.front());
        maxStrike_ = std::max(maxStrike_, s.strikes.back());
    }

    std::cout << "VolSurface: built " << slices_.size() << " expiry slices\n";
    std::cout << "  Strike range:  [" << minStrike_ << ", " << maxStrike_ << "]\n";
    std::cout << "  Expiry range:  [" << minExpiry_ << ", " << maxExpiry_ << "] years\n";
}

double VolumeSurface::interpolate(double strike, double T) const {
    if (slices_.empty()) return -1.0;

    if (T <= slices_.front().T)
        return slices_.front().spline->evaluate(strike);
    if (T >= slices_.back().T)
        return slices_.back().spline->evaluate(strike);

    
    int lo = 0, hi = (int)slices_.size() - 1;
    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        if (slices_[mid].T < T) lo = mid;
        else                     hi = mid;
    }

    double T0 = slices_[lo].T;
    double T1 = slices_[hi].T;
    double iv0 = slices_[lo].spline->evaluate(strike);
    double iv1 = slices_[hi].spline->evaluate(strike);

    double alpha = (T - T0) / (T1 - T0);
    return iv0 + alpha * (iv1 - iv0);
}

//CSV export
void VolumeSurface::exportToCSV(const std::string& outputPath,
    int strikeSteps,
    int expirySteps) const {

    std::filesystem::path path(outputPath);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }

    std::ofstream file(outputPath);
    if (!file.is_open()) {
        throw std::runtime_error("VolSurface: cannot open " + outputPath);
    }

    
    if (!file.is_open()) {
        std::cerr << "VolSurface: cannot open " << outputPath << "\n";
        return;
    }

    file << "strike,expiry,impliedVol\n";

    double strikeStep = (maxStrike_ - minStrike_) / strikeSteps;
    double expiryStep = (maxExpiry_ - minExpiry_) / expirySteps;

    int written = 0;
    for (int j = 0; j <= expirySteps; j++) {
        double T = minExpiry_ + j * expiryStep;
        for (int i = 0; i <= strikeSteps; i++) {
            double K = minStrike_ + i * strikeStep;
            double iv = interpolate(K, T);
            if (iv <= 0.0) continue; 

            file << std::fixed << std::setprecision(6)
                << K << ","
                << T << ","
                << iv << "\n";
            written++;
        }
    }

    std::cout << "VolSurface: wrote " << written
        << " points to " << outputPath << "\n";
}