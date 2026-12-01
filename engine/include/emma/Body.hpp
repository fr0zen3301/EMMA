#pragma once
#include "emma/Vector3D.hpp"
#include <cstdint>
#include <deque>
#include <optional>
#include <string>

namespace emma {

struct Rgb {
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
};

enum class BodyClass { RockyBody, NeptuneLike, GasGiant, BrownDwarf, Star };

// Ordinary bodies have a surface. A black hole has only a horizon, and swallows what it touches.
// A neutron star is a 12 km ball of neutrons that collapses into a black hole if it gets too heavy
enum class BodyType { Ordinary, BlackHole, NeutronStar };

// A point on a body's trail, and when the body was there
struct TrailPoint {
    Vector3D position;
    double time;  // days since time 0
};

// An exact circular orbit, for a body too close to a spinning black hole for Newton's gravity:
// Miller's planet. Its place is worked out from the time instead of stepped, it pulls on nothing,
// and collisions leave it alone (docs/gargantua.md)
struct PinnedOrbit {
    Vector3D center;     // what it goes round, which stays put
    Vector3D x, y;       // two directions at right angles in the orbit's plane: it goes from x toward y
    double radius = 0.0; // AU
    double rate = 0.0;   // radians per day, as a far-away clock measures them
    double phase = 0.0;  // radians, where it is at time 0
    double clockRate = 1.0;  // how fast a clock on it runs, against a far-away one
};

class Body {
public:
    // Color of a black hole's trail and preview
    static constexpr Rgb HOLE_COLOR{255, 150, 70};
    // Color of a neutron star: blackbody(40000), the hottest the color table goes. Real ones are
    // hotter still: middle-aged ones measure 0.5 to 1 million K (Yakovlev & Pethick 2004)
    static constexpr Rgb NEUTRON_STAR_COLOR{151, 185, 255};

    // A body you add: its radius and color come from its mass
    Body(double mass, const Vector3D& position, const Vector3D& velocity);
    // A real body from a preset, with measured values
    Body(std::string name, std::string kind, double mass, double radius, Rgb color,
         const Vector3D& position, const Vector3D& velocity);
    // Makes a black hole. Its radius is its horizon, set by its mass and spin (0 to 0.998)
    static Body blackHole(std::string name, std::string kind, double mass, double spin, const Vector3D& spinAxis,
                          const Vector3D& position, const Vector3D& velocity);
    // Makes a neutron star. Its radius is neutronstar::RADIUS_KM whatever its mass
    static Body neutronStar(std::string name, std::string kind, double mass, const Vector3D& position,
                            const Vector3D& velocity);

    double mass;
    double radius;
    Vector3D position;
    Vector3D velocity;
    Vector3D acceleration;      // AU per day^2
    Vector3D previousPosition;  // where the body was at the start of the step
    Rgb color;
    std::string name;           // empty for bodies you add
    std::string kind;           // e.g. "G2V star"; empty for bodies you add
    bool alive = true;

    BodyType type = BodyType::Ordinary;
    // Black holes only
    double spin = 0.0;                 // 0 = no spin, up to 0.998
    Vector3D spinAxis{0.0, 0.0, 1.0};  // unit length, ecliptic frame

    std::deque<TrailPoint> trail;
    Vector3D trailHeading;

    std::optional<PinnedOrbit> pinned;  // set for a body on an exact orbit, like Miller's planet
    
    bool isNamed() const { return !name.empty(); }
    bool isBlackHole() const { return type == BodyType::BlackHole; }
    bool isNeutronStar() const { return type == BodyType::NeutronStar; }
    std::string description() const {
        if (!kind.empty()) return kind;
        if (isNeutronStar()) return describeNeutronStar();
        return isBlackHole() ? describeBlackHole(mass) : describe(mass);
    }
    // What it's made of, by mass. Empty for kinds that don't have it yet (personal/composition-draft.md)
    std::string composition() const;
    // Its layers, one per line. Empty for kinds that don't have them yet
    std::string structure() const;

    static BodyClass classify(double mass);
    static std::string describe(double mass);       // class, with spectral type for stars
    static std::string describeBlackHole(double mass);  // stellar-mass, intermediate or supermassive
    static std::string describeNeutronStar();           // the same for every mass
    static double radiusForMass(double mass);       // AU
    static double stellarTemperature(double mass);  // K, main-sequence estimate
    static Rgb colorForMass(double mass);
    static Rgb blackbody(double kelvin);
};

} // namespace emma
