#ifndef GREEKS_H
#define GREEKS_H
#define _USE_MATH_DEFINES

#include <cmath>
#include <vector>

class Greeks {
public:

	static double CallDelta(double S0, double K, double r, double sigma, double T, double q = 0.0);
	static double PutDelta(double S0, double K, double r, double sigma, double T, double q = 0.0);
	static double Gamma(double S0, double K, double r, double sigma, double T, double q = 0.0);
	static double Vega(double S0, double K, double r, double sigma, double T, double q = 0.0);
	static double CallTheta(double S0, double K, double r, double sigma, double T, double q = 0.0);
	static double PutTheta(double S0, double K, double r, double sigma, double T, double q = 0.0);
	static double CallRho(double S0, double K, double r, double sigma, double T, double q = 0.0);
	static double PutRho(double S0, double K, double r, double sigma, double T, double q = 0.0);
};

#endif
