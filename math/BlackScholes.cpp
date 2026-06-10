#define _USE_MATH_DEFINES
#include <cmath>
#include "BlackScholes.h"
#include <iostream>

EuropeanOption::EuropeanOption(double S, double K, double r, double sigma, double T, double q) :
	spotPrice(S), strikePrice(K), interestRate(r), volatility(sigma), timeOfExpiry(T), dividend(q) {

}
double EuropeanOption::CalculateD1() {
	return (std::log(spotPrice / strikePrice) + (interestRate - dividend + std::pow(volatility, 2) / 2.0) * timeOfExpiry) / (volatility * std::sqrt(timeOfExpiry));
}
double EuropeanOption::CalculateD2() {
	return CalculateD1() - (volatility * std::sqrt(timeOfExpiry));
}
double EuropeanOption::Call(double S, double K, double r, double sigma, double T, double q) {
	if (S <= 0 || K <= 0 || sigma <= 0 || T <= 0) throw std::invalid_argument("Invalid inputs");
	double d1 = (std::log(S / K) + (r - q + 0.5 * std::pow(sigma, 2)) * T) / (sigma * std::sqrt(T));
	double d2 = d1 - sigma * std::sqrt(T);
	return S * std::exp(-q * T) * NormalCDF(d1) - K * std::exp(-r * T) * NormalCDF(d2);
}

double EuropeanOption::Put(double S, double K, double r, double sigma, double T, double q) {
	if (S <= 0 || K <= 0 || sigma <= 0 || T <= 0) throw std::invalid_argument("Invalid inputs");
	double d1 = (std::log(S / K) + (r - q + 0.5 * std::pow(sigma, 2)) * T) / (sigma * std::sqrt(T));
	double d2 = d1 - sigma * std::sqrt(T);
	return K * std::exp(-r * T) * NormalCDF(-d2) - S * std::exp(-q * T) * NormalCDF(-d1);
}
double EuropeanOption::Call() {
	return Call(spotPrice, strikePrice, interestRate, volatility, timeOfExpiry, dividend);
}
double EuropeanOption::Put() {
	return Put(spotPrice, strikePrice, interestRate, volatility, timeOfExpiry, dividend);
}
double EuropeanOption::IVCall(double marketPrice) {
	double initialVol = volatility;
	for (int i = 0; i < 50; i++)
	{
		double diff = Call() - marketPrice;
		if (abs(diff) < 0.000001)
		{
			return volatility;
		}
		double vega = spotPrice * exp(-dividend * timeOfExpiry) * NormalPDF(CalculateD1()) * sqrt(timeOfExpiry);
		if (vega < 0.000001) break;

		volatility -= diff / vega;
	}
	double res = volatility;
	volatility = initialVol;
	return res;
}
double EuropeanOption::IVPut(double marketPrice) {
	double initialVol = volatility;
	for (int i = 0; i < 50; i++)
	{
		double diff = Put() - marketPrice;
		if (abs(diff) < 0.000001)
		{
			return volatility;
		}
		double vega = spotPrice * exp(-dividend * timeOfExpiry) * NormalPDF(CalculateD1()) * sqrt(timeOfExpiry);
		if (vega < 0.000001) break;

		volatility -= diff / vega;
	}
	double res = volatility;
	volatility = initialVol;
	return res;
}