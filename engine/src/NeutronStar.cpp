#include "emma/NeutronStar.hpp"
#include <cmath>

namespace emma::neutronstar {

namespace {

// The hypergeometric function F(a, b; c; z), summed term by term. Each term is the one before
// times (a + n)(b + n) / ((c + n)(n + 1)) z. When a is a negative whole number the terms reach 0
// and stay there, and the series is a polynomial; the loop stops at the first 0, before c + n can
// reach 0 too (it does for Gamma1, where c = -4). Otherwise it stops once a term no longer
// changes the sum. Written by Claude at your request, 29 November 2026
double hypergeometric(double a, double b, double c, double z) {
    double sum = 1.0, term = 1.0;
    for (int n = 0; n < 200; ++n) {
        term *= (a + n) * (b + n) / ((c + n) * (n + 1)) * z;
        if (term == 0.0) break;
        sum += term;
        if (std::abs(term) < 1e-16 * std::abs(sum)) break;
    }
    return sum;
}

}

// Landry & Poisson (2014), eq. 1.2 with l = 2, z = 2C
double surfaceGamma1(double c) {
    const double z = 2.0 * c;
    return 3.0 * (1.0 - c) * hypergeometric(-2.0, -2.0, -4.0, z) - 2.0 * hypergeometric(-2.0, -3.0, -4.0, z);
}

double surfaceGamma2(double c) {
    const double z = 2.0 * c;
    return 0.5 * (1.0 - c) * hypergeometric(3.0, 3.0, 6.0, z) + 0.5 * hypergeometric(3.0, 2.0, 6.0, z);
}

}
