#include "CubicSpline.h"
#include <stdexcept>
#include <algorithm>
CubicSpline::CubicSpline(const std::vector<double>& x,
    const std::vector<double>& y)
    : x_(x), y_(y) {
    if (x_.size() < 2)
        throw std::invalid_argument("CubicSpline needs at least 2 points");
    if (x_.size() != y_.size())
        throw std::invalid_argument("x and y must be the same size");
    solve();
}

void CubicSpline::solve() {
    int n = (int)x_.size();
    m_.resize(n, 0.0);

   
    std::vector<double> h(n - 1), alpha(n - 1);
    for (int i = 0; i < n - 1; i++)
        h[i] = x_[i + 1] - x_[i];

    for (int i = 1; i < n - 1; i++)
        alpha[i] = (3.0 / h[i]) * (y_[i + 1] - y_[i])
        - (3.0 / h[i - 1]) * (y_[i] - y_[i - 1]);

    std::vector<double> l(n, 1.0), mu(n, 0.0), z(n, 0.0);

    for (int i = 1; i < n - 1; i++) {
        l[i] = 2.0 * (x_[i + 1] - x_[i - 1]) - h[i - 1] * mu[i - 1];
        mu[i] = h[i] / l[i];
        z[i] = (alpha[i] - h[i - 1] * z[i - 1]) / l[i];
    }

    for (int j = n - 2; j >= 0; j--)
        m_[j] = z[j] - mu[j] * m_[j + 1];
}

double CubicSpline::evaluate(double xi) const {
    int n = (int)x_.size();

    
    if (xi <= x_.front()) return y_.front();
    if (xi >= x_.back())  return y_.back();

    
    int i = (int)(std::lower_bound(x_.begin(), x_.end(), xi) - x_.begin()) - 1;
    i = std::max(0, std::min(i, n - 2));

    double h = x_[i + 1] - x_[i];
    double t = (xi - x_[i]) / h;
    double t2 = t * t;
    double t3 = t2 * t;

    
    return (2 * t3 - 3 * t2 + 1) * y_[i]
        + (t3 - 2 * t2 + t) * h * m_[i]
        + (-2 * t3 + 3 * t2) * y_[i + 1]
        + (t3 - t2) * h * m_[i + 1];
}