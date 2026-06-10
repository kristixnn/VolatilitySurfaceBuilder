#pragma once
#include <vector>
#include <map>
#include <string>
#include "CSVParser.h"
#include "CubicSpline.h"

struct SurfacePoint {
    double strike;
    double expiry;//year fraction
    double impliedVol;
};

class VolumeSurface {
public:
    explicit VolumeSurface(const std::vector<OptionRow>& rows);

    //Interpolate IV at any (strike, T)
    double interpolate(double strike, double T) const;

    //Write a grid of (strike, expiry, impliedVol) to CSV for plotting
    void exportToCSV(const std::string& outputPath,
        int strikeSteps = 50,
        int expirySteps = 30) const;

    //How many expiry slices were built
    int sliceCount() const { return (int)slices_.size(); }

private:
    struct ExpirySlice {
        double T;// year fraction for this expiry
        std::vector<double> strikes;
        std::vector<double> vols;
        CubicSpline* spline;      

        ExpirySlice() : T(0), spline(nullptr) {}
        ~ExpirySlice() { delete spline; }

        ExpirySlice(const ExpirySlice&) = delete;
        ExpirySlice& operator=(const ExpirySlice&) = delete;

        ExpirySlice(ExpirySlice&& o) noexcept
            : T(o.T), strikes(std::move(o.strikes)),
            vols(std::move(o.vols)), spline(o.spline)
        {
            o.spline = nullptr;
        }
    };

    std::vector<ExpirySlice> slices_;   
    double minStrike_ = 0;
    double maxStrike_ = 0;
    double minExpiry_ = 0;
    double maxExpiry_ = 0;

    void buildSlices(const std::vector<OptionRow>& rows);
};