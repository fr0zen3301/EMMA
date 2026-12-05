#include "emma/Gravity.hpp"
#include "emma/Constants.hpp"
#include "emma/FrameDragging.hpp"
#include "emma/GravitationalWaves.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace emma {

void Gravity::markHosts(const std::vector<Body>& bodies, std::vector<char>& marks) {
    const std::size_t n = bodies.size();
    marks.assign(n, 0);
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    const std::size_t k = std::min(RELATIVITY_HOSTS, n);
    std::partial_sort(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(k), order.end(),
                      [&bodies](std::size_t a, std::size_t b) {
                          return bodies[a].mass != bodies[b].mass ? bodies[a].mass > bodies[b].mass : a < b;
                      });
    for (std::size_t i = 0; i < k; ++i) marks[order[i]] = 1;
}

void Gravity::accelerate(std::vector<Body>& bodies) {
    const std::size_t n = bodies.size();
    const double eps2 = SOFTENING * SOFTENING;
    const double gr = relativity * RELATIVITY_PULL;

    // The waves' pull on a pair, split so the pair's momentum doesn't change
    auto waves = [this](Body& a, Body& b, double soft2) {
        const double total = a.mass + b.mass;
        if (radiation == 0.0 || total <= 0.0) return;
        const Vector3D pull =
            gw::radiationPull(a.position - b.position, a.velocity - b.velocity, a.mass, b.mass, soft2) * radiation;
        a.acceleration += pull * (b.mass / total);
        b.acceleration -= pull * (a.mass / total);
    };

    // Frame dragging round a spinning black hole: its pull on the other body, scaled like the
    // relativity term, and the opposite on the hole, so the pair's momentum doesn't change. It's square
    // to their relative motion, so it does no work (docs/lense-thirring.md)
    auto dragBy = [this](Body& hole, Body& other, double soft2) {
        if (!hole.isBlackHole() || hole.spin == 0.0 || hole.mass <= 0.0) return;
        const Vector3D j = framedrag::holeSpinPerMass(hole.mass, hole.spin, hole.spinAxis);
        const Vector3D pull = framedrag::pull(other.position - hole.position, other.velocity - hole.velocity,
                                              units::G * hole.mass, j, units::SPEED_OF_LIGHT, soft2) *
                              relativity;
        other.acceleration += pull;
        hole.acceleration -= pull * (other.mass / hole.mass);
    };
    auto drag = [&dragBy](Body& a, Body& b, double soft2) {
        dragBy(a, b, soft2);
        dragBy(b, a, soft2);
    };

    if (n <= DIRECT_LIMIT) {
        // Each pair pulls on both bodies equally (Newton's third law), softened by its own length
        for (Body& b : bodies) b.acceleration = Vector3D();
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                const Vector3D d = bodies[j].position - bodies[i].position;
                const double soft2 = softening2(bodies[i], bodies[j]);
                const double r2 = d.lengthSquared() + soft2;
                double s = units::G / (r2 * std::sqrt(r2));
                if (gr != 0.0) s += gr * (bodies[i].mass + bodies[j].mass) / (r2 * r2);
                bodies[i].acceleration += d * (s * bodies[j].mass);
                bodies[j].acceleration -= d * (s * bodies[i].mass);
                waves(bodies[i], bodies[j], soft2);
                if (gr != 0.0) drag(bodies[i], bodies[j], soft2);
            }
        }
        return;
    }

    // The tree keeps one softening for every pair
    tree.build(bodies);
    for (std::size_t i = 0; i < n; ++i) bodies[i].acceleration = tree.acceleration(i, THETA, eps2);
    if (gr == 0.0 && radiation == 0.0) return;

    // Add the relativity pull and the waves for pairs that include a heavy body, counting each pair once
    markHosts(bodies, hosts);
    for (std::size_t h = 0; h < n; ++h) {
        if (!hosts[h]) continue;
        for (std::size_t i = 0; i < n; ++i) {
            if (i == h || (hosts[i] && i < h)) continue;
            if (gr != 0.0) {
                const Vector3D d = bodies[i].position - bodies[h].position;
                const double r2 = d.lengthSquared() + eps2;
                const double s = gr * (bodies[h].mass + bodies[i].mass) / (r2 * r2);
                bodies[h].acceleration += d * (s * bodies[i].mass);
                bodies[i].acceleration -= d * (s * bodies[h].mass);
                drag(bodies[h], bodies[i], eps2);
            }
            waves(bodies[h], bodies[i], eps2);
        }
    }
}

double Gravity::potentialEnergy(const std::vector<Body>& bodies) const {
    const std::size_t n = bodies.size();
    // The relativity term's energy uses half the pull's constant
    const double gr = 0.5 * relativity * RELATIVITY_PULL;
    std::vector<char> marks;
    const bool everyPair = n <= DIRECT_LIMIT;
    if (gr != 0.0 && !everyPair) markHosts(bodies, marks);

    double potential = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            // The same softening as the forces: each pair its own, or one for all with the tree
            const double soft2 = everyPair ? softening2(bodies[i], bodies[j]) : SOFTENING * SOFTENING;
            const double r2 = (bodies[j].position - bodies[i].position).lengthSquared() + soft2;
            const double mi = bodies[i].mass, mj = bodies[j].mass;
            potential -= units::G * mi * mj / std::sqrt(r2);
            if (gr != 0.0 && (everyPair || marks[i] || marks[j])) potential -= gr * mi * mj * (mi + mj) / r2;
        }
    }
    return potential;
}

double Gravity::wavePower(const std::vector<Body>& bodies) const {
    if (radiation == 0.0) return 0.0;
    const std::size_t n = bodies.size();

    // The energy a pair loses each day: the waves' pull on its reduced mass, against its velocity
    auto loss = [this](const Body& a, const Body& b, double soft2) {
        const double total = a.mass + b.mass;
        if (total <= 0.0) return 0.0;
        const Vector3D v = a.velocity - b.velocity;
        const Vector3D pull = gw::radiationPull(a.position - b.position, v, a.mass, b.mass, soft2) * radiation;
        return -(a.mass * b.mass / total) * pull.dot(v);
    };

    double power = 0.0;
    if (n <= DIRECT_LIMIT) {
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = i + 1; j < n; ++j) power += loss(bodies[i], bodies[j], softening2(bodies[i], bodies[j]));
        return power;
    }

    // With the tree, the same pairs the forces use: those that include a heavy body
    std::vector<char> marks;
    markHosts(bodies, marks);
    const double eps2 = SOFTENING * SOFTENING;
    for (std::size_t h = 0; h < n; ++h) {
        if (!marks[h]) continue;
        for (std::size_t i = 0; i < n; ++i) {
            if (i == h || (marks[i] && i < h)) continue;
            power += loss(bodies[h], bodies[i], eps2);
        }
    }
    return power;
}

} // namespace emma
