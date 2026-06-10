#ifndef BLACK_SCHOLES_H
#define BLACK_SCHOLES_H

#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif

#include <cmath>
#include <algorithm>
#include <stdexcept>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_SQRT1_2
#define M_SQRT1_2 0.70710678118654752440
#endif

inline double NormalCDF(double d) {
	return 0.5 * std::erfc(-d * std::sqrt(0.5));
}
//Cumulative Distribution Function-The area under the bell curve
inline double NormalPDF(double d) {
	return ((1.0) / (sqrt(2.0 * M_PI))) * exp((-pow(d, 2)) / 2.0);
}
class EuropeanOption {
public:
	EuropeanOption(double S, double K, double r, double sigma, double T, double q);
	static double Call(double S, double K, double r, double sigma, double T, double q = 0.0);
	static double Put(double S, double K, double r, double sigma, double T, double q = 0.0);
	double Call();
	double Put();
	double IVCall(double marketPrice);
	double IVPut(double marketPrice);
private:
	double spotPrice;
	double strikePrice;
	double timeOfExpiry;
	double interestRate;
	double volatility;
	double dividend;
	double marketPrice;
	double closingPrice;
	double CalculateD1();
	double CalculateD2();
};




#endif