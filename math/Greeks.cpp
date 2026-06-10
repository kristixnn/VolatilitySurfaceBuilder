#define _USE_MATH_DEFINES
#include <cmath>
#include <iostream>
#include <vector>
#include "Greeks.h"
#include "BlackScholes.h"

//greeks for black scholes
double Greeks::CallDelta(double S0, double K, double r, double sigma, double T, double q) {

	double d1 = (std::log(S0 / K) + (r - q + 0.5 * std::pow(sigma, 2)) * T) / (sigma * std::sqrt(T));

	return std::exp(-q * T) * NormalCDF(d1);
}
double Greeks::PutDelta(double S0, double K, double r, double sigma, double T, double q) {
	double d1 = (std::log(S0 / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
	return  std::exp(-q * T) * (NormalCDF(d1) - 1.0);
}
double Greeks::Gamma(double S0, double K, double r, double sigma, double T, double q) {
	double d1 = (std::log(S0 / K) + (r - q + 0.5 * std::pow(sigma, 2)) * T) / (sigma * std::sqrt(T));
	return (NormalPDF(d1) * std::exp(-q * T)) / (S0 * sigma * std::sqrt(T));
}
double Greeks::Vega(double S0, double K, double r, double sigma, double T, double q) {
	double d1 = (std::log(S0 / K) + (r - q + 0.5 * std::pow(sigma, 2)) * T) / (sigma * std::sqrt(T));
	return S0 * std::exp(-q * T) * NormalPDF(d1) * std::sqrt(T);
}
double Greeks::CallTheta(double S0, double K, double r, double sigma, double T, double q) {
	double d1 = (std::log(S0 / K) + (r - q + 0.5 * std::pow(sigma, 2)) * T) / (sigma * std::sqrt(T));
	double d2 = d1 - sigma * std::sqrt(T);
	return -(S0 * std::exp(-q * T) * NormalPDF(d1) * sigma) / (2.0 * std::sqrt(T))
		+ q * S0 * std::exp(-q * T) * NormalCDF(d1)
		- r * K * std::exp(-r * T) * NormalCDF(d2);
}
double Greeks::PutTheta(double S0, double K, double r, double sigma, double T, double q) {
	double d1 = (std::log(S0 / K) + (r - q + 0.5 * std::pow(sigma, 2)) * T) / (sigma * std::sqrt(T));
	double d2 = d1 - sigma * std::sqrt(T);
	return -(S0 * std::exp(-q * T) * NormalPDF(d1) * sigma) / (2.0 * std::sqrt(T))
		- q * S0 * std::exp(-q * T) * NormalCDF(-d1)
		+ r * K * std::exp(-r * T) * NormalCDF(-d2);
}
double Greeks::CallRho(double S0, double K, double r, double sigma, double T, double q) {
	double d2 = (std::log(S0 / K) + (r - q - 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
	return K * T * std::exp(-r * T) * NormalCDF(d2);
}
double Greeks::PutRho(double S0, double K, double r, double sigma, double T, double q) {
	double d2 = (std::log(S0 / K) + (r - q - 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
	return -K * T * std::exp(-r * T) * NormalCDF(-d2);
}

