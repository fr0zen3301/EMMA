#pragma once
#include "emma/Constants.hpp"
#include "emma/Vector3D.hpp"
#include <cmath>

// Gravitational waves from a pair of bodies: the pull that drains their orbit, and Peters'
// formulas for how fast it shrinks. Units are EMMA's: AU, Msun and days.
// Theory in personal/neutron-star-merger-draft.md (docs/neutron-star-merger.md once reviewed)
namespace emma::gw {

// The speed of light to the fifth power, which sets how weak the waves' pull is
constexpr double C5 = units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT *
                      units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT;

// The pull on a pair from the energy its waves carry away, at 2.5 post-Newtonian order in
// harmonic coordinates (Pati & Will 2002, arXiv:gr-qc/0201001). x = x1 - x2 and v = v1 - v2.
// The result changes the pair's relative velocity, so body 1 gets (m2 / M) of it and body 2
// gets -(m1 / M). eps2 is the pair's softening, squared. AU per day^2
inline Vector3D radiationPull(const Vector3D& x, const Vector3D& v, double m1, double m2, double eps2 = 0.0) {
    const double total = m1 + m2;
    if (total <= 0.0) return Vector3D();
    const double eta = m1 * m2 / (total * total);
    const double r = std::sqrt(x.lengthSquared() + eps2);
    const Vector3D n = x / r;
    const double rdot = n.dot(v);
    const double v2 = v.lengthSquared();
    const double gm = units::G * total;
    const double strength = 1.6 * eta * gm * gm / (C5 * r * r * r);  // (8/5) eta (GM)^2 / (c^5 r^3)
    return (n * (rdot * (3.0 * v2 + (17.0 / 3.0) * gm / r)) - v * (v2 + 3.0 * gm / r)) * strength;
}

// Peters (1964): the days until a circular orbit of separation a (AU) shrinks to nothing
inline double mergerTime(double m1, double m2, double a) {
    const double g3 = units::G * units::G * units::G;
    return (5.0 / 256.0) * C5 * a * a * a * a / (g3 * m1 * m2 * (m1 + m2));
}

// The separation (AU) of a pair whose waves have frequency waveHz. The waves have twice the
// orbit's frequency, so the orbit turns pi * waveHz radians a second; Kepler's law does the rest
inline double separationAt(double totalMass, double waveHz) {
    const double omega = units::PI * waveHz * units::SECONDS_PER_DAY;  // radians per day
    return std::cbrt(units::G * totalMass / (omega * omega));
}

// The chirp mass, (m1 m2)^(3/5) / (m1 + m2)^(1/5): the mix of the two masses the waves measure best
inline double chirpMass(double m1, double m2) {
    return std::pow(m1 * m2, 0.6) / std::pow(m1 + m2, 0.2);
}

}
