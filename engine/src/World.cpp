#include "emma/World.hpp"
#include <cmath>

namespace emma {

void World::moveToBarycenter() {
    double m = 0.0;
    Vector3D r, p;
    for (const Body& b : bodies) {
        m += b.mass;
        r += b.position * b.mass;
        p += b.velocity * b.mass;
    }
    if (m <= 0.0) return;
    const Vector3D com = r / m, drift = p / m;
    for (Body& b : bodies) {
        b.position -= com;
        b.velocity -= drift;
        b.previousPosition = b.position;
    }
}

void World::recordTrails() {
    // Add a point each time a body's direction has turned by TRAIL_TURN
    static const double cosTurn = std::cos(TRAIL_TURN);
    for (Body& b : bodies) {
        const double speed = b.velocity.magnitude();
        if (speed <= 0.0) continue;
        const Vector3D heading = b.velocity / speed;
        if (!b.trail.empty() && heading.dot(b.trailHeading) > cosTurn) continue;
        b.trail.push_back(TrailPoint{b.position, time});
        if (b.trail.size() > MAX_TRAIL) b.trail.pop_front();
        b.trailHeading = heading;
    }
}

void World::placePinned() {
    for (Body& b : bodies) {
        if (!b.pinned) continue;
        const PinnedOrbit& o = *b.pinned;
        const double angle = o.phase + o.rate * time;
        const double c = std::cos(angle), s = std::sin(angle);
        b.position = o.center + (o.x * c + o.y * s) * o.radius;
        b.velocity = (o.y * c - o.x * s) * (o.radius * o.rate);
        b.previousPosition = b.position;
        b.acceleration = Vector3D();
    }
}

double World::kineticEnergy() const {
    double kinetic = 0.0;
    for (const Body& b : bodies) kinetic += 0.5 * b.mass * b.velocity.lengthSquared();
    return kinetic;
}

Vector3D World::angularMomentum() const {
    Vector3D l;
    for (const Body& b : bodies) l += b.position.cross(b.velocity) * b.mass;
    return l;
}

} // namespace emma
