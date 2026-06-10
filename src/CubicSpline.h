#pragma once
#include <vector>

class CubicSpline {
public:
	CubicSpline(const std::vector<double>& x, const std::vector<double>& y);
	double evaluate(double xi) const;
private:
	std::vector<double> x_, y_;
	std::vector<double> m_;
	void solve();
};

