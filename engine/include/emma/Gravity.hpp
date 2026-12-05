#pragma once
#include "emma/Body.hpp"
#include "emma/Constants.hpp"
#include "emma/Octree.hpp"
#include <algorithm>
#include <cstddef>
#include <vector>

namespace emma {

// Newton's gravity: exact for up to DIRECT_LIMIT bodies, a Barnes-Hut tree above that.
// Plus general relativity's main effect: orbits slowly turn, a little each lap
// (43" a century for Mercury). See docs/relativity.md. Frame dragging round spinning black holes
// (docs/lense-thirring.md). And the pull of gravitational waves, which drains tight orbits until
// the bodies merge
class Gravity {
public:
    static constexpr double SOFTENING = 1e-7;        // AU (15 km): stops the force blowing up at zero distance
    // A pair is softened by the smaller of SOFTENING and this share of their radii added up, so
    // two neutron stars, 24 km apart when they touch, aren't softened where it matters
    static constexpr double PAIR_SOFTENING = 0.01;
    static constexpr double THETA = 0.5;             // Barnes-Hut opening angle
    static constexpr std::size_t DIRECT_LIMIT = 64;  // up to this many bodies, exact pairwise forces
    // Above DIRECT_LIMIT, relativity and the waves only act on pairs that include one of this
    // many heaviest bodies, to keep it fast
    static constexpr std::size_t RELATIVITY_HOSTS = 16;
    // 6 G^2 / c^2, the strength of the relativity pull
    static constexpr double RELATIVITY_PULL =
        6.0 * units::G * units::G / (units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT);

    // 0 = Newton only, 1 = real relativity, more = exaggerated so it shows on screen. Scales frame
    // dragging too
    double relativity = 1.0;
    // 0 = no gravitational waves, 1 = real, more = exaggerated so a wider pair spirals in
    double radiation = 1.0;

    // Sets every body's acceleration, in AU/day^2
    void accelerate(std::vector<Body>& bodies);
    // Total potential energy, matching the forces exactly. Msun AU^2 / day^2
    double potentialEnergy(const std::vector<Body>& bodies) const;
    // How fast gravitational waves carry energy away right now, from the same pairs the forces
    // use. Msun AU^2 / day^3
    double wavePower(const std::vector<Body>& bodies) const;

    // A pair's softening length, squared (AU^2), from the two bodies' radii. A pair whose radii
    // add up to nothing gets SOFTENING
    static double softening2(double radiusA, double radiusB) {
        const double reach = radiusA + radiusB;
        const double eps = reach > 0.0 ? std::min(SOFTENING, PAIR_SOFTENING * reach) : SOFTENING;
        return eps * eps;
    }
    static double softening2(const Body& a, const Body& b) { return softening2(a.radius, b.radius); }

private:
    // Marks the heaviest bodies for the relativity term and the waves
    static void markHosts(const std::vector<Body>& bodies, std::vector<char>& hosts);

    Octree tree;
    std::vector<char> hosts;
};

}
