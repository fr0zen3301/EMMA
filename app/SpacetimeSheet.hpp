#pragma once
#include "emma/Constants.hpp"
#include "emma/Vector3D.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

// Math for the bent grid. The sheet dips where clocks run slower, near masses.
// psi = G M / (c^2 r) is how much slower. See docs/spacetime-grid.md
namespace sheet {

// A mass that bends the sheet. Its well stops getting deeper inside its radius
struct Mass {
    emma::Vector3D at;
    double mass = 0.0;
    double radius = 0.0;
};

// G/c^2 in AU per solar mass (about 1.48 km)
constexpr double GM_PER_C2 = emma::units::G / (emma::units::SPEED_OF_LIGHT * emma::units::SPEED_OF_LIGHT);

// How deep one mass's well is at distance r. Inside radius s it levels off smoothly
inline double well(double mass, double r, double s) {
    if (r >= s && r > 0.0) return GM_PER_C2 * mass / r;
    if (s <= 0.0) return 0.0;  // right on a point mass: no sensible value
    return GM_PER_C2 * mass * (3.0 * s * s - r * r) / (2.0 * s * s * s);
}

// How steep one mass's well is at offset d from it
inline emma::Vector3D wellSlope(double mass, const emma::Vector3D& d, double s) {
    const double r = d.magnitude();
    const double reach = std::max(r, s);
    if (reach <= 0.0) return emma::Vector3D();
    return d * (-GM_PER_C2 * mass / (reach * reach * reach));
}

// psi at p: all the wells added up. smoothing widens narrow wells so grid lines can't miss them
inline double depthAt(const std::vector<Mass>& masses, const emma::Vector3D& p, double smoothing = 0.0) {
    double psi = 0.0;
    for (const Mass& m : masses) psi += well(m.mass, (p - m.at).magnitude(), std::max(m.radius, smoothing));
    return psi;
}

inline emma::Vector3D slopeAt(const std::vector<Mass>& masses, const emma::Vector3D& p, double smoothing = 0.0) {
    emma::Vector3D slope;
    for (const Mass& m : masses) slope += wellSlope(m.mass, p - m.at, std::max(m.radius, smoothing));
    return slope;
}

// How much slower a clock runs at depth psi (0 = normal, 1 = stopped, as at a horizon)
inline double clockSlowdown(double psi) {
    const double rate = 1.0 - 2.0 * psi;
    return rate > 0.0 ? 1.0 - std::sqrt(rate) : 1.0;
}

// The most compact a ball of even density can be, as Rs / R: at 8/9 the clock at its center
// stops (Buchdahl 1959). Anything more compact, like a black hole's horizon, has stopped clocks inside
constexpr double BUCHDAHL = 8.0 / 9.0;

// A clock's rate inside a ball of even density, as a share of the rate far away, from
// Schwarzschild's exact interior solution (1916). rsOverR is the ball's Schwarzschild radius over
// its radius, rOverR how far out the clock is: 0 at the center, 1 at the surface, where it meets
// sqrt(1 - Rs/r) outside
inline double evenBallRate(double rsOverR, double rOverR) {
    const double surface = std::sqrt(std::max(0.0, 1.0 - rsOverR));
    const double here = std::sqrt(std::max(0.0, 1.0 - rsOverR * rOverR * rOverR));
    return std::max(0.0, 1.5 * surface - 0.5 * here);
}

// Which mass the readout counts exactly at p: the one whose ball p is in (the smallest, if it's
// in more than one), or else the one whose well is deepest there. -1 if there are none
inline int ownMass(const std::vector<Mass>& masses, const emma::Vector3D& p) {
    int own = -1;
    bool inside = false;
    double best = -1.0;
    for (std::size_t i = 0; i < masses.size(); ++i) {
        const Mass& m = masses[i];
        const double r = (p - m.at).magnitude();
        const bool in = r < m.radius;
        if (in && (!inside || m.radius < masses[static_cast<std::size_t>(own)].radius)) {
            own = static_cast<int>(i);
            inside = true;
        } else if (!inside) {
            const double depth = well(m.mass, r, m.radius);
            if (depth > best) {
                best = depth;
                own = static_cast<int>(i);
            }
        }
    }
    return own;
}

// How much slower a clock at p runs than one far away (0 = normal, 1 = stopped), for the readout.
// The mass ownMass picks is counted exactly: sqrt(1 - Rs/r) outside it, Schwarzschild's interior
// solution inside it, and stopped inside anything at or past Buchdahl's limit. Every other mass
// adds its well on top, the weak-field way depthAt adds them
inline double clockSlowdownAt(const std::vector<Mass>& masses, const emma::Vector3D& p) {
    const int own = ownMass(masses, p);
    if (own < 0) return 0.0;
    const Mass& m = masses[static_cast<std::size_t>(own)];
    const double rs = 2.0 * GM_PER_C2 * m.mass;
    const double r = (p - m.at).magnitude();
    double rate = 1.0;
    if (rs <= 0.0) rate = 1.0;
    else if (r >= m.radius && r > 0.0) rate = std::sqrt(std::max(0.0, 1.0 - rs / r));
    else if (rs >= BUCHDAHL * m.radius) rate = 0.0;
    else rate = evenBallRate(rs / m.radius, r / m.radius);

    double others = 0.0;
    for (std::size_t i = 0; i < masses.size(); ++i)
        if (static_cast<int>(i) != own) others += well(masses[i].mass, (p - masses[i].at).magnitude(), masses[i].radius);
    rate *= std::sqrt(std::max(0.0, 1.0 - 2.0 * others));
    return 1.0 - rate;
}

// Is p inside a body's ball, one less compact than Buchdahl's limit? The readout then says the
// body is counted as if its density were even
inline bool insideBody(const std::vector<Mass>& masses, const emma::Vector3D& p) {
    for (const Mass& m : masses)
        if ((p - m.at).magnitude() < m.radius && 2.0 * GM_PER_C2 * m.mass < BUCHDAHL * m.radius) return true;
    return false;
}

// The sheet as seen by someone falling freely at a point. They can't feel an even pull, so
// the sheet's level and slope there are taken away. That's what lets Earth's own dip show
// when you follow Earth
struct FallingFrame {
    emma::Vector3D at;
    double level = 0.0;
    emma::Vector3D slope;
};

inline FallingFrame fallingAt(const std::vector<Mass>& masses, const emma::Vector3D& at, double smoothing = 0.0) {
    return FallingFrame{at, depthAt(masses, at, smoothing), slopeAt(masses, at, smoothing)};
}

// How much deeper than the falling point the sheet is at p
inline double dip(const std::vector<Mass>& masses, const FallingFrame& frame, const emma::Vector3D& p,
                  double smoothing = 0.0) {
    return depthAt(masses, p, smoothing) - frame.level - frame.slope.dot(p - frame.at);
}

}
