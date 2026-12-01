#pragma once
#include "emma/Constants.hpp"
#include <cmath>

// A spinning (Kerr) black hole's orbits, and Gargantua and Miller's planet from Kip Thorne's
// The Science of Interstellar. Theory in docs/gargantua.md.
//
// Lengths are in units of GM/c^2 and times in GM/c^3, so the formulas carry no constants. A hole
// that doesn't spin has its horizon at 2 and its innermost stable orbit at 6. Radii are the
// Boyer-Lindquist r, the coordinate the formulas use.
//
// The spin a runs from 0 to 1. Near 1, a double can't hold it precisely: 1 - 10^-14 is stored with
// a 1% error in the 10^-14. So these functions take the shortfall, 1 - a, and work out what they
// need from it without subtracting from 1
namespace emma::kerr {

// 1 - a^2 from the shortfall d = 1 - a, without losing digits: (1 - a)(1 + a) = d (2 - d)
inline double oneMinusSpinSquared(double shortfall) { return shortfall * (2.0 - shortfall); }

// The horizon: r+ = 1 + sqrt(1 - a^2)
inline double horizon(double shortfall) { return 1.0 + std::sqrt(oneMinusSpinSquared(shortfall)); }

// The innermost stable circular orbit for an orbit going round the same way as the hole spins
// (Bardeen, Press & Teukolsky 1972): 6 without spin, 1 at the maximum
inline double innermostStableOrbit(double shortfall) {
    const double a = 1.0 - shortfall;
    const double z1 = 1.0 + std::cbrt(oneMinusSpinSquared(shortfall)) * (std::cbrt(2.0 - shortfall) + std::cbrt(shortfall));
    const double z2 = std::sqrt(3.0 * a * a + z1 * z1);
    return 3.0 + z2 - std::sqrt((3.0 - z1) * (3.0 + z1 + 2.0 * z2));
}

// How fast a circular orbit in the hole's equator goes round, going the same way as the hole
// spins, in radians per GM/c^3 of a far-away clock: 1 / (r^(3/2) + a)
inline double orbitAngularSpeed(double r, double shortfall) {
    return 1.0 / (r * std::sqrt(r) + (1.0 - shortfall));
}

// How fast a clock on that orbit runs, against a far-away one:
// dtau/dt = r^(3/4) sqrt(r^(3/2) - 3 r^(1/2) + 2a) / (r^(3/2) + a). Without spin it's sqrt(1 - 3/r).
// Near the horizon of a hole spinning almost as fast as it can, the part under the square root is
// about 10^-9, the difference of numbers near 3, and a double would lose seven of its digits. Written
// as (sqrt(r) - 1)^2 (sqrt(r) + 2) - 2 (1 - a), the same thing exactly, with sqrt(r) - 1 worked out
// as (r - 1) / (sqrt(r) + 1), it loses none
inline double orbitClockRate(double r, double shortfall) {
    const double s = std::sqrt(r);
    const double sMinus1 = (r - 1.0) / (s + 1.0);
    const double inside = sMinus1 * sMinus1 * (s + 2.0) - 2.0 * shortfall;
    if (inside <= 0.0) return 0.0;  // inside the photon orbit: no circular orbit for anything with mass
    return std::pow(r, 0.75) * std::sqrt(inside) / (r * s + (1.0 - shortfall));
}

// The radius of the circular orbit whose clock runs at rate, found by halving the range: the
// rate grows steadily outward from the innermost stable orbit
inline double radiusForClockRate(double rate, double shortfall) {
    double lo = innermostStableOrbit(shortfall), hi = 1e6;
    for (int i = 0; i < 200; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (orbitClockRate(mid, shortfall) < rate) lo = mid;
        else hi = mid;
    }
    return 0.5 * (lo + hi);
}

// arccos(a) from the shortfall, keeping its digits near a = 1: cos t = 1 - 2 sin^2(t/2), so
// sin^2(t/2) = (1 - a)/2
inline double spinAngle(double shortfall) { return 2.0 * std::asin(std::sqrt(0.5 * shortfall)); }

// The circular photon orbits in the hole's equator: r = 2 (1 + cos(2/3 arccos(-a))) for light going
// round the same way as the hole spins, and r = 2 (1 + cos(2/3 arccos(a))) the other way. Both are
// at 3 without spin; at the maximum, 1 and 4
inline double photonOrbit(double shortfall, bool prograde) {
    const double angle = prograde ? units::PI - spinAngle(shortfall) : spinAngle(shortfall);
    return 2.0 * (1.0 + std::cos(2.0 / 3.0 * angle));
}

// How far the shadow's edge is from the middle along the hole's equator, seen from far away in the
// equator: the impact parameter b = L/E of light on that photon orbit. The general formula,
// b = -(r^3 - 3r^2 + a^2 r + a^2) / (a (r - 1)) (Bardeen 1973; Teo 2003), with r (r - 3)^2 = 4a^2 for
// these orbits put in, comes out as sqrt(r) (r + 3) / 2 on both sides. sqrt(27) without spin; at the
// maximum, 2 on the side turning toward the eye and 7 on the other
inline double shadowEdge(double shortfall, bool prograde) {
    const double r = photonOrbit(shortfall, prograde);
    return 0.5 * std::sqrt(r) * (r + 3.0);
}

// The energy and angular momentum of a circular orbit in the equator, per unit mass, going round the
// same way as the hole spins (Bardeen, Press & Teukolsky 1972). The disk's brightness test uses them
inline double orbitEnergy(double r, double shortfall) {
    const double a = 1.0 - shortfall, s = std::sqrt(r);
    return (r * s - 2.0 * s + a) / (std::pow(r, 0.75) * std::sqrt(r * s - 3.0 * s + 2.0 * a));
}
inline double orbitAngularMomentum(double r, double shortfall) {
    const double a = 1.0 - shortfall, s = std::sqrt(r);
    return (r * r - 2.0 * a * s + a * a) / (std::pow(r, 0.75) * std::sqrt(r * s - 3.0 * s + 2.0 * a));
}

// How brightly a thin disk's surface shines at r, in the gas's own frame, for a disk whose gas spirals
// in through circular orbits and falls freely from the innermost stable one (Page & Thorne 1974).
// With x = sqrt(r), x0 = sqrt of the innermost stable orbit and x1, x2, x3 the roots of
// x^3 - 3x + 2a = 0, it's 3 / (2 x^4 (x^3 - 3x + 2a)) times
// [x - x0 - 3/2 a ln(x/x0) - sum over i of 3 (xi - a)^2 / (xi (xi - xj)(xi - xk)) ln((x - xi)/(x0 - xi))],
// in units of the inflow rate times c^6 / (4 pi G^2 M^2). It's 0 at the inner edge, and far out it falls
// as 3 / (2 r^3), the disk round an ordinary star. Its digits hold up to spin 0.9999, the most it's
// used at: x1 and x2 meet at the maximum
inline double diskFlux(double r, double shortfall) {
    const double isco = innermostStableOrbit(shortfall);
    if (r <= isco) return 0.0;
    const double a = 1.0 - shortfall;
    const double x = std::sqrt(r), x0 = std::sqrt(isco);
    const double third = spinAngle(shortfall) / 3.0;
    const double roots[3] = {2.0 * std::cos(third - units::PI / 3.0), 2.0 * std::cos(third + units::PI / 3.0),
                             -2.0 * std::cos(third)};
    double sum = x - x0 - 1.5 * a * std::log(x / x0);
    for (int i = 0; i < 3; ++i) {
        const double xi = roots[i], xj = roots[(i + 1) % 3], xk = roots[(i + 2) % 3];
        if (std::abs(xi) < 1e-12) continue;  // without spin one root is 0, and its term with it
        sum -= 3.0 * (xi - a) * (xi - a) / (xi * (xi - xj) * (xi - xk)) * std::log((x - xi) / (x0 - xi));
    }
    // x^3 - 3x + 2a, written as in orbitClockRate so it keeps its digits near x = 1
    const double xMinus1 = (r - 1.0) / (x + 1.0);
    const double cubic = xMinus1 * xMinus1 * (x + 2.0) - 2.0 * shortfall;
    return 1.5 * sum / (r * r * cubic);
}

// Where to draw a circular orbit round a hole drawn with another spin: as far outside the drawn hole's
// innermost stable orbit, as a share of the gap between that orbit and the horizon, as it really is
// outside the real one. Miller's planet is 1.10 of the gap out
inline double drawnOrbitRadius(double r, double shortfall, double drawnShortfall) {
    const double share = (r - horizon(shortfall)) / (innermostStableOrbit(shortfall) - horizon(shortfall));
    return horizon(drawnShortfall) + share * (innermostStableOrbit(drawnShortfall) - horizon(drawnShortfall));
}

// GM/c^2 in AU and GM/c^3 in days, for a mass in solar masses
inline double lengthAU(double massSolar) {
    return units::G * massSolar / (units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT);
}
inline double timeDays(double massSolar) {
    return units::G * massSolar / (units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT);
}

// ---------------------------------------------------------------------------- Gargantua

// From Kip Thorne, The Science of Interstellar (2014): Gargantua's mass is 100 million Suns, and its
// spin falls short of the maximum by about one part in 100 trillion, which is what makes one hour
// on Miller's planet last seven years on Earth. Real holes are thought to spin up to about 0.998 by
// swallowing a disk (Thorne 1974); this is Thorne's story value
inline constexpr const char* NAME = "Gargantua";
constexpr double MASS = 1e8;              // Msun
constexpr double SPIN_SHORTFALL = 1e-14;  // 1 - a

// Miller's planet: one hour there is seven years far away, so its clock runs 7 x 365.25 x 24 =
// 61,362 times slow. Its orbit is the circular one with that clock rate, which lands just outside
// the innermost stable orbit. Thorne gives its period as about 1.7 hours
inline constexpr const char* MILLER = "Miller's planet";
constexpr double MILLER_SLOWDOWN = 7.0 * units::DAYS_PER_YEAR * 24.0;  // 61,362

// How Gargantua is drawn. The shader works in floats, about 7 digits, which can't hold 1 - 10^-14. Past
// 1 - 10^-4 the shadow's flattened edge moves less than half a pixel from the Go to distance, so that's
// the spin the picture uses. With the shader's step budget the edge is drawn 0.9 px from Thorne's
// (test kerr_spin_cap)
constexpr double DRAWN_SHORTFALL = 1e-4;
// The film's own pictures used spin 0.6, and left out the Doppler and gravitational shifts
// (James et al. 2015)
constexpr double FILM_SPIN = 0.6;

}
