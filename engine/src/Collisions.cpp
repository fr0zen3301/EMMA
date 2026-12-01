#include "emma/Collisions.hpp"
#include "emma/BlackHole.hpp"
#include "emma/NeutronStar.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace emma {

namespace {

// Did a and b touch during the last step?
bool sweptContact(const Body& a, const Body& b) {
    const Vector3D start = b.previousPosition - a.previousPosition;
    const Vector3D motion = (b.position - a.position) - start;
    const double mm = motion.lengthSquared();
    const double t = mm > 0.0 ? std::clamp(-start.dot(motion) / mm, 0.0, 1.0) : 0.0;
    const Vector3D closest = start + motion * t;
    // Two neutron stars stretch each other, so their surfaces meet before their round radii would
    const double reach = a.isNeutronStar() && b.isNeutronStar() ? neutronstar::contactDistanceAU(a.mass, b.mass)
                                                                : a.radius + b.radius;
    return closest.lengthSquared() <= reach * reach;
}

// How far a body can reach along x, for the quick check: a neutron star a little further, since a
// companion can stretch it
double reachOf(const Body& b) {
    return b.isNeutronStar() ? neutronstar::TIDAL_REACH * b.radius : b.radius;
}

void mergePair(std::vector<Body>& bodies, std::size_t a, std::size_t b, std::vector<MergeFlash>& flashes) {
    // The heavier body survives and keeps its name, color and trail. A black hole always
    // survives. Mass and momentum are kept. A neutron star pushed over its maximum mass
    // collapses into a black hole
    const bool holeA = bodies[a].isBlackHole(), holeB = bodies[b].isBlackHole();
    const std::size_t keepIndex = holeA != holeB ? (holeA ? a : b) : (bodies[a].mass >= bodies[b].mass ? a : b);
    const std::size_t goneIndex = keepIndex == a ? b : a;
    Body& keep = bodies[keepIndex];
    Body& gone = bodies[goneIndex];

    const double total = keep.mass + gone.mass;
    // If neither body has mass, the merged body sits halfway between them
    const double wk = total > 0.0 ? keep.mass / total : 0.5;
    const double wg = total > 0.0 ? gone.mass / total : 0.5;
    keep.position = keep.position * wk + gone.position * wg;
    keep.previousPosition = keep.previousPosition * wk + gone.previousPosition * wg;
    keep.velocity = keep.velocity * wk + gone.velocity * wg;
    // Keep the acceleration too, so the next step starts right
    keep.acceleration = keep.acceleration * wk + gone.acceleration * wg;

    if (keep.isBlackHole()) {
        // The horizon grows with the mass. The spin stays the same for now
        keep.radius = blackhole::horizonRadiusAU(total, keep.spin);
    } else if (keep.isNeutronStar()) {
        // Under the maximum it keeps its radius, since every neutron star gets the same one
        if (total > neutronstar::MAX_MASS) {
            keep.type = BodyType::BlackHole;
            keep.spin = 0.0;    // for now; real merger remnants spin
            keep.kind.clear();  // a kind like "Pulsar" no longer fits, so description() names the hole
            keep.color = Body::HOLE_COLOR;
            keep.radius = blackhole::horizonRadiusAU(total, 0.0);
        }
    } else if (keep.isNamed()) {
        const double rk = keep.radius, rg = gone.radius;
        keep.radius = std::cbrt(rk * rk * rk + rg * rg * rg);  // volumes add
    } else {
        keep.radius = Body::radiusForMass(total);
        keep.color = Body::colorForMass(total);
    }
    keep.mass = total;
    gone.alive = false;
    flashes.push_back(MergeFlash{keep.position, 0.f});
}

} // namespace

bool resolveCollisions(std::vector<Body>& bodies, std::vector<MergeFlash>& flashes) {
    const std::size_t n = bodies.size();
    if (n < 2) return false;

    // Only check pairs that overlap along x, to skip most pairs quickly
    struct Span {
        double lo, hi;
        std::size_t index;
    };
    std::vector<Span> spans;
    spans.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const Body& b = bodies[i];
        spans.push_back(Span{std::min(b.previousPosition.x, b.position.x) - reachOf(b),
                             std::max(b.previousPosition.x, b.position.x) + reachOf(b), i});
    }
    std::sort(spans.begin(), spans.end(), [](const Span& l, const Span& r) { return l.lo < r.lo; });

    bool merged = false;
    for (std::size_t s = 0; s < n; ++s) {
        for (std::size_t t = s + 1; t < n && spans[t].lo <= spans[s].hi; ++t) {
            const std::size_t i = spans[s].index, j = spans[t].index;
            if (!bodies[i].alive || !bodies[j].alive) continue;
            // A body on an exact orbit isn't moved by gravity, so it can't run into anything. Miller's
            // planet is so close to Gargantua's horizon that drawn in flat space the two would
            // touch, though they don't: see docs/gargantua.md
            if (bodies[i].pinned || bodies[j].pinned) continue;
            if (sweptContact(bodies[i], bodies[j])) {
                mergePair(bodies, i, j, flashes);
                merged = true;
            }
        }
    }

    if (merged)
        bodies.erase(std::remove_if(bodies.begin(), bodies.end(), [](const Body& b) { return !b.alive; }),
                     bodies.end());
    return merged;
}

} // namespace emma
