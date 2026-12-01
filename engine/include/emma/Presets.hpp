#pragma once
#include "emma/Body.hpp"
#include "emma/Constants.hpp"
#include "emma/Vector3D.hpp"
#include <array>
#include <cstddef>
#include <vector>

namespace emma {

// Listed in the sidebar in this order. The list of names in Ui.cpp must follow it
enum class Preset {
    SolarSystem = 0,
    AlphaCentauri = 1,
    GalacticCenter = 2,
    NeutronStarMerger = 3,
    Quasar = 4,
    Gargantua = 5,
    Empty = 6
};

// How many gas clouds the quasar scene puts in 3C 273's broad-line region
constexpr std::size_t QUASAR_CLOUDS = 48;

// The solar system's bodies: Sun, Mercury, Venus, Earth, Moon, Mars, Jupiter, Saturn,
// Uranus, Neptune
constexpr std::size_t SOLAR_BODY_COUNT = 10;

// Measured positions and velocities for the solar system (AU, AU/day)
struct SolarSnapshot {
    double julianDay = 0.0;  // UTC
    std::array<Vector3D, SOLAR_BODY_COUNT> position;
    std::array<Vector3D, SOLAR_BODY_COUNT> velocity;
};

// A preset's bodies and settings
struct Scenario {
    std::vector<Body> bodies;
    double step = 0.1;               // days, the base time step
    bool hasCalendar = false;        // true when time 0 is a real date
    double epoch = units::J2000_JD;  // Julian day at time 0
    double viewRadius = 2.0;         // AU, what the camera should show
    Vector3D lookDirection;          // which way the camera should look; zero for any
    double timeScale = 30.0;         // simulated days per real second
    // Where the scene is: its origin's position from the Sun, in Galactic coordinates and parsecs.
    // The sky is seen from there (personal/sky-elsewhere-draft.md)
    Vector3D placePc;
};

// Two bodies on a circular orbit round their center of mass, in the xy plane, turning
// counterclockwise seen from above like the planets. relativity is Gravity's factor: the
// relativity term pulls harder, so a circular orbit needs more speed
struct CircularPair {
    CircularPair(double mass1, double mass2, double separation, double relativity);

    double speed;  // AU per day: how fast the two move relative to each other
    Vector3D position1, velocity1;
    Vector3D position2, velocity2;
};

// Builds a preset. The solar system uses the snapshot if there is one, else average orbits.
// relativity is Gravity's factor, for presets that start bodies on circular orbits
Scenario makeScenario(Preset preset, const SolarSnapshot* snapshot = nullptr, double relativity = 1.0);

}
