#pragma once
#include "emma/Constants.hpp"
#include "emma/Vector3D.hpp"
#include <cmath>

// Frame dragging, the Lense-Thirring effect: a spinning mass drags space round with it, so the
// orbits near it slowly turn about its spin axis. Gravity adds this pull round spinning black
// holes. See docs/lense-thirring.md
namespace emma::framedrag {

// A spinning black hole's angular momentum per unit of its mass, J / M = a* G M / c, along its spin
// axis (unit length). AU^2 / day
inline Vector3D holeSpinPerMass(double mass, double spin, const Vector3D& axis) {
    return axis * (spin * units::G * mass / units::SPEED_OF_LIGHT);
}

// The pull of frame dragging on a body at r from a spinning mass, moving at v relative to it:
//
//   2 G M / (c^2 r^3) [ 3 / r^2 (r x v)(r . j) + v x j ]
//
// with gm = G M and j its angular momentum per unit mass. This is the IERS Conventions (2010)
// equation 10.12 with general relativity's gamma = 1, for a body much lighter than the mass. It's
// square to v, so it never speeds the body up or slows it down. soft2 softens r like Newton's pull.
// Any units, as long as all of them match: EMMA's AU and days, or SI for an Earth satellite
inline Vector3D pull(const Vector3D& r, const Vector3D& v, double gm, const Vector3D& j, double c,
                     double soft2 = 0.0) {
    const double r2 = r.lengthSquared() + soft2;
    const double r3 = r2 * std::sqrt(r2);
    return (r.cross(v) * (3.0 * r.dot(j) / r2) + v.cross(j)) * (2.0 * gm / (c * c * r3));
}

// How fast that pull turns an orbit's ascending node about the spin axis, averaged over an orbit:
// 2 G J / (c^2 a^3 (1 - e^2)^(3/2)), radians per unit time. j is the size of J / M, so G J = gm j.
// The same for every tilt of the orbit (Lense & Thirring 1918)
inline double nodeRate(double gm, double j, double a, double e, double c) {
    const double p = 1.0 - e * e;
    return 2.0 * gm * j / (c * c * a * a * a * p * std::sqrt(p));
}

// And how fast it turns the pericenter within the orbit's plane: -6 G J cos i / (c^2 a^3 (1 - e^2)^(3/2)),
// with i the orbit's tilt to the mass's equator. Backward for an orbit going round the way the mass spins
inline double pericenterRate(double gm, double j, double a, double e, double cosTilt, double c) {
    return -3.0 * cosTilt * nodeRate(gm, j, a, e, c);
}

} // namespace emma::framedrag
