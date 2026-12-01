#include "emma/Presets.hpp"
#include "emma/Galaxy.hpp"
#include "emma/Gravity.hpp"
#include "emma/Kerr.hpp"
#include "emma/Quasar.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>

namespace emma {

namespace {

struct OrbitState {
    Vector3D position;
    Vector3D velocity;
};

// Position and velocity on an ellipse around the central body, from its orbit's shape and
// angles (in degrees). mu = G (M + m)
OrbitState keplerState(double mu, double a, double e, double longPeriDeg, double meanLongDeg,
                       double inclDeg = 0.0, double nodeDeg = 0.0) {
    const double varpi = longPeriDeg * units::DEG;
    const double node = nodeDeg * units::DEG;
    const double incl = inclDeg * units::DEG;
    const double argPeri = varpi - node;
    const double M = std::remainder((meanLongDeg - longPeriDeg) * units::DEG, 2.0 * units::PI);

    // Solve Kepler's equation for where the body is on its ellipse
    double E = e < 0.8 ? M : units::PI;
    for (int i = 0; i < 50; ++i) {
        const double f = E - e * std::sin(E) - M;
        E -= f / (1.0 - e * std::cos(E));
        if (std::abs(f) < 1e-14) break;
    }

    const double nu = 2.0 * std::atan2(std::sqrt(1.0 + e) * std::sin(0.5 * E),
                                       std::sqrt(1.0 - e) * std::cos(0.5 * E));
    const double r = a * (1.0 - e * std::cos(E));
    const double h = std::sqrt(mu / (a * (1.0 - e * e)));

    const double cw = std::cos(argPeri), sw = std::sin(argPeri);
    const double ci = std::cos(incl), si = std::sin(incl);
    const double cn = std::cos(node), sn = std::sin(node);
    auto orient = [&](double px, double py) {
        const double x1 = px * cw - py * sw;
        const double y1 = px * sw + py * cw;
        const double y2 = y1 * ci;
        return Vector3D(x1 * cn - y2 * sn, x1 * sn + y2 * cn, y1 * si);
    };

    const Vector3D position = orient(r * std::cos(nu), r * std::sin(nu));
    // Velocity in the orbit's plane, then turned into place
    const Vector3D velocity = orient(-h * std::sin(nu), h * (e + std::cos(nu)));
    return OrbitState{position, velocity};
}

struct SolarBodyInfo {
    const char* name;
    const char* kind;
    double mass;      // Msun, including any moons (IAU 2009)
    double radiusKm;  // mean radius
    Rgb color;
};

// The solar system's bodies. The Sun's color comes from its temperature
const SolarBodyInfo SOLAR_BODIES[SOLAR_BODY_COUNT] = {
    {"Sun", "G2V star", 1.0, 695700.0, Rgb{}},
    {"Mercury", "Rocky planet", 1.0 / 6023597.4, 2439.7, Rgb{151, 151, 159}},
    {"Venus", "Rocky planet", 1.0 / 408523.71, 6051.8, Rgb{227, 208, 160}},
    {"Earth", "Rocky planet", units::EARTH_MASS, 6371.0, Rgb{79, 141, 224}},
    {"Moon", "Moon of Earth", units::EARTH_MASS / 81.30056, 1737.4, Rgb{200, 200, 196}},
    {"Mars", "Rocky planet", 1.0 / 3098703.59, 3389.5, Rgb{193, 92, 52}},
    {"Jupiter", "Gas giant", 1.0 / 1047.348644, 69911.0, Rgb{216, 184, 140}},
    {"Saturn", "Gas giant", 1.0 / 3497.9018, 58232.0, Rgb{227, 207, 150}},
    {"Uranus", "Ice giant", 1.0 / 22902.98, 25362.0, Rgb{175, 219, 229}},
    {"Neptune", "Ice giant", 1.0 / 19412.26, 24622.0, Rgb{91, 125, 225}},
};

struct Elements {
    std::size_t body;                             // index into SOLAR_BODIES
    double a, e, longPeri, meanLong, incl, node;  // AU, -, degrees, degrees, degrees, degrees
};

// Average orbits for the year 2000 (Standish, JPL). Earth and the Moon are placed separately
const Elements PLANET_ELEMENTS[] = {
    {1, 0.38709927, 0.20563593, 77.45779628, 252.25032350, 7.00497902, 48.33076593},
    {2, 0.72333566, 0.00677672, 131.60246718, 181.97909950, 3.39467605, 76.67984255},
    {5, 1.52371034, 0.09339410, -23.94362959, -4.55343205, 1.84969142, 49.55953891},
    {6, 5.20288700, 0.04838624, 14.72847983, 34.39644051, 1.30439695, 100.47390909},
    {7, 9.53667594, 0.05386179, 92.59887831, 49.95424423, 2.48599187, 113.66242448},
    {8, 19.18916464, 0.04725744, 170.95427630, 313.23810451, 0.77263783, 74.01692503},
    {9, 30.06992276, 0.00859048, 44.96476227, -55.12002969, 1.77004347, 131.78422574},
};

Scenario solarSystem(const SolarSnapshot* snapshot) {
    Scenario s;
    s.step = 0.1;          // days
    s.hasCalendar = true;
    s.viewRadius = 1.8;    // Mars's orbit fills the view
    s.timeScale = 30.0;    // a year in about 12 seconds

    std::array<Vector3D, SOLAR_BODY_COUNT> position, velocity;
    if (snapshot) {
        // Today's measured positions, from JPL Horizons
        position = snapshot->position;
        velocity = snapshot->velocity;
        s.epoch = snapshot->julianDay;
    } else {
        // No download: use the average orbits for 2000
        s.epoch = units::J2000_JD;
        for (const Elements& el : PLANET_ELEMENTS) {
            const double mu = units::G * (1.0 + SOLAR_BODIES[el.body].mass);
            const OrbitState o = keplerState(mu, el.a, el.e, el.longPeri, el.meanLong, el.incl, el.node);
            position[el.body] = o.position;
            velocity[el.body] = o.velocity;
        }

        // Earth and the Moon: put their shared center on its orbit, then each around it
        const double earthMass = SOLAR_BODIES[3].mass, moonMass = SOLAR_BODIES[4].mass;
        const double pairMass = earthMass + moonMass;
        const OrbitState bary = keplerState(units::G * (1.0 + pairMass), 1.00000261, 0.01671123,
                                            102.93768193, 100.46457166, -0.00001531, 0.0);
        const OrbitState moon = keplerState(units::G * pairMass, 384400.0 / units::KM_PER_AU, 0.0549,
                                            218.3164477 - 134.9633964, 218.3164477, 5.145396, 125.0445479);
        position[3] = bary.position - moon.position * (moonMass / pairMass);
        velocity[3] = bary.velocity - moon.velocity * (moonMass / pairMass);
        position[4] = bary.position + moon.position * (earthMass / pairMass);
        velocity[4] = bary.velocity + moon.velocity * (earthMass / pairMass);
    }

    for (std::size_t i = 0; i < SOLAR_BODY_COUNT; ++i) {
        const SolarBodyInfo& info = SOLAR_BODIES[i];
        const Rgb color = i == 0 ? Body::blackbody(units::SUN_TEMPERATURE) : info.color;
        s.bodies.emplace_back(info.name, info.kind, info.mass, info.radiusKm / units::KM_PER_AU, color,
                              position[i], velocity[i]);
    }
    return s;
}

// Alpha Centauri A and B, 1.3384 pc away (Kervella et al. 2016, A&A 594, A107), at right ascension
// 14h 39m 35.9s, declination -60 50' 07" (sciencenotes.org's ten brightest stars)
constexpr double ALPHA_CEN_PC = 1.3384;
constexpr double ALPHA_CEN_RA_DEG = 15.0 * (14.0 + 39.0 / 60.0 + 35.9 / 3600.0);
constexpr double ALPHA_CEN_DEC_DEG = -(60.0 + 50.0 / 60.0 + 7.0 / 3600.0);

Scenario alphaCentauri() {
    Scenario s;
    s.step = 1.0;
    s.hasCalendar = false;
    s.viewRadius = 22.0;
    s.timeScale = 2.0 * units::DAYS_PER_YEAR;  // two years a second: one orbit in 40 s
    s.placePc = galaxy::skyDirection(ALPHA_CEN_RA_DEG, ALPHA_CEN_DEC_DEG) * ALPHA_CEN_PC;

    // Start with the two stars at their closest
    const double mA = 1.0788, mB = 0.9092, total = mA + mB;
    const double period = 79.91 * units::DAYS_PER_YEAR;
    const double a = std::cbrt(units::G * total * period * period / (4.0 * units::PI * units::PI));
    const OrbitState rel = keplerState(units::G * total, a, 0.5179, 0.0, 0.0);

    s.bodies.emplace_back("Alpha Centauri A", "G2V star", mA, 1.2234 * units::SOLAR_RADIUS_AU,
                          Body::blackbody(5790.0), rel.position * (-mB / total), rel.velocity * (-mB / total));
    s.bodies.emplace_back("Alpha Centauri B", "K1V star", mB, 0.8632 * units::SOLAR_RADIUS_AU,
                          Body::blackbody(5260.0), rel.position * (mA / total), rel.velocity * (mA / total));
    return s;
}

// Sgr A* and the S-stars (GRAVITY 2022, A&A 657, L12). The mass and distance were
// measured together, so they must be used together
constexpr double GRAVITY_MASS = 4.297e6;  // Msun
constexpr double GRAVITY_R0_PC = 8277.0;  // pc

// An orbit as measured on the sky. Angles are in degrees
struct SkyOrbit {
    const char* name;
    double a;       // arcseconds
    double e;
    double incl, node, argPeri;
    double tPeri;   // year of pericenter
};

// The four stars' orbits
const SkyOrbit S_STARS[] = {
    {"S2", 0.12495, 0.88441, 134.70, 228.19, 66.25, 2018.3789},
    {"S29", 0.3975, 0.9693, 144.37, 7.00, 205.79, 2021.4104},
    {"S38", 0.14254, 0.8145, 166.65, 109.45, 27.17, 2022.7044},
    {"S55", 0.10440, 0.7267, 158.52, 314.94, 322.78, 2021.6940},
};

constexpr double START_YEAR = 2017.0;  // just before S2's 2018 close pass

double julianDayOfYear(double year) {
    return units::J2000_JD + (year - 2000.0) * units::DAYS_PER_YEAR;
}

Scenario sgrAStars() {
    Scenario s;
    s.step = 1.0;             // days
    s.hasCalendar = true;
    s.epoch = julianDayOfYear(START_YEAR);
    s.viewRadius = 1500.0;    // AU: the inner orbits fill the view
    s.timeScale = 0.5 * units::DAYS_PER_YEAR;  // half a year a second: one lap of S2 in 32 s

    // The orbits are measured as seen from Earth, so the camera starts out looking from Earth too
    const galaxy::SkyFrame sky = galaxy::skyFrame(galaxy::SGR_A_RA, galaxy::SGR_A_DEC);
    s.lookDirection = sky.away;
    s.placePc = galaxy::skyDirection(galaxy::SGR_A_RA / units::DEG, galaxy::SGR_A_DEC / units::DEG) * GRAVITY_R0_PC;

    // No spin, to match how the ray tracer draws it
    s.bodies.push_back(Body::blackHole("Sgr A*", "Supermassive black hole", GRAVITY_MASS, 0.0,
                                       galaxy::toEcliptic(galaxy::sgrASpinAxis()), Vector3D(), Vector3D()));

    for (const SkyOrbit& star : S_STARS) {
        // Only S2's mass is known (Habibi et al. 2017). The others get no mass: they're far too
        // light to change the orbits anyway
        const bool s2 = &star == &S_STARS[0];
        const double mass = s2 ? 13.6 : 0.0;
        const double mu = units::G * (GRAVITY_MASS + mass);
        const double a = star.a * GRAVITY_R0_PC;  // arcseconds to AU
        const double period = 2.0 * units::PI * std::sqrt(a * a * a / mu);  // days
        const double meanAnomaly = 360.0 * (s.epoch - julianDayOfYear(star.tPeri)) / period;  // degrees
        // Place the star on its orbit, then turn the result from sky directions into EMMA's frame
        const double longPeri = star.node + star.argPeri;
        const OrbitState o = keplerState(mu, a, star.e, longPeri, longPeri + meanAnomaly, star.incl, star.node);
        const Vector3D position = sky.north * o.position.x + sky.east * o.position.y + sky.away * o.position.z;
        const Vector3D velocity = sky.north * o.velocity.x + sky.east * o.velocity.y + sky.away * o.velocity.z;
        if (s2)
            s.bodies.emplace_back(star.name, "B0-B3 V star", mass, 5.53 * units::SOLAR_RADIUS_AU,
                                  Body::blackbody(28513.0), position, velocity);
        else
            s.bodies.emplace_back(star.name, "S-star, mass not measured", 0.0, 0.0, Body::blackbody(20000.0),
                                  position, velocity);
    }
    return s;
}

// The speed two bodies need, relative to each other, to stay on a circular orbit: the pull of
// Gravity's forces at that separation, Newton's plus the relativity term, times the separation.
// v^2 = GM / r + k (6 G^2 / c^2) M^2 / r^2, with k the relativity factor. AU per day
double circularSpeed(double totalMass, double separation, double relativity) {
    const double newton = units::G * totalMass / separation;
    const double extra = relativity * Gravity::RELATIVITY_PULL * totalMass * totalMass / (separation * separation);
    return std::sqrt(newton + extra);
}

// GW170817's two neutron stars, with spins kept small (GWTC-1: Abbott et al. 2019, PRX 9, 031040)
constexpr double GW170817_PRIMARY = 1.46;    // Msun
constexpr double GW170817_SECONDARY = 1.27;  // Msun
// Where the scene starts. At this separation the waves pass about 200 Hz, and 0.4 s are left
// until the stars touch (Abbott et al. 2017, ApJL 848, L12)
constexpr double MERGER_START_KM = 100.0;
constexpr double MERGER_VIEW_KM = 150.0;     // how much of the scene the camera shows
constexpr double MERGER_VIEW_TILT = 30.0;    // degrees above the orbit the camera looks from
// NGC 4993, GW170817's galaxy, 40 Mpc away. The direction isn't used: from that far, the Sun's
// sky and its neighbors have all faded out
constexpr double MERGER_DISTANCE_PC = 4.0e7;

Scenario neutronStarMerger(double relativity) {
    Scenario s;
    s.step = 1e-8;  // days (0.86 ms): the last orbits take about a millisecond
    s.hasCalendar = false;
    s.viewRadius = MERGER_VIEW_KM / units::KM_PER_AU;
    const double tilt = MERGER_VIEW_TILT * units::DEG;
    s.lookDirection = Vector3D(0.0, std::cos(tilt), -std::sin(tilt));
    s.timeScale = 0.01 / units::SECONDS_PER_DAY;  // 0.01 s a second: the first orbits take about a second
    s.placePc = Vector3D(0.0, 0.0, MERGER_DISTANCE_PC);

    const CircularPair pair(GW170817_PRIMARY, GW170817_SECONDARY, MERGER_START_KM / units::KM_PER_AU, relativity);
    s.bodies.push_back(
        Body::neutronStar("GW170817 primary", "", GW170817_PRIMARY, pair.position1, pair.velocity1));
    s.bodies.push_back(
        Body::neutronStar("GW170817 secondary", "", GW170817_SECONDARY, pair.position2, pair.velocity2));
    return s;
}

// 3C 273, the first quasar found: its black hole, and the gas clouds of its broad-line region as
// GRAVITY modeled them in 2018 (docs/quasars.md). The hole's axis is the jet's, tipped 12 degrees
// from our line of sight toward the jet's position angle on the sky. The clouds are on circular
// orbits, the model GRAVITY fitted, and weigh nothing next to the hole. relativity is Gravity's factor:
// its extra pull needs a little more speed for an orbit to stay circular, as for the merger's pair
Scenario quasar3C273(double relativity) {
    Scenario s;
    s.step = 10.0;  // days: the innermost clouds take about 29 years to go round
    s.hasCalendar = false;
    const double meanRadius = quasar::BLR_RADIUS_LIGHT_DAYS * quasar::AU_PER_LIGHT_DAY;  // about 25,000 AU
    s.viewRadius = 2.0 * meanRadius;
    s.timeScale = 5.0 * units::DAYS_PER_YEAR;  // five years a second: a cloud at the mean radius goes round in 49 s
    // Seen from Earth, the way GRAVITY saw it
    const galaxy::SkyFrame sky = galaxy::skyFrame(quasar::RA_DEG * units::DEG, quasar::DEC_DEG * units::DEG);
    s.lookDirection = sky.away;
    s.placePc = galaxy::skyDirection(quasar::RA_DEG, quasar::DEC_DEG) * quasar::DISTANCE_PC;

    // The axis the jet comes toward us along, and the disk and clouds turn around
    const double incl = quasar::INCLINATION_DEG * units::DEG, pa = quasar::JET_PA_DEG * units::DEG;
    const Vector3D onSky = sky.north * std::cos(pa) + sky.east * std::sin(pa);
    const Vector3D axis = (sky.away * -std::cos(incl) + onSky * std::sin(incl)).normalized();
    s.bodies.push_back(Body::blackHole(quasar::NAME, "Supermassive black hole, a quasar", quasar::MASS, 0.0, axis,
                                       Vector3D(), Vector3D()));

    // Two directions flat across the disk
    const Vector3D across = axis.cross(sky.away).normalized();
    const Vector3D across2 = axis.cross(across);

    // GRAVITY's model spreads the clouds from 0.23 of the mean radius outward, over a distribution
    // whose shape it fitted too. Here the shape is an exponential, cut off at 4, and the radii are its
    // quantiles, evenly spaced through it, so their average stays within a few percent of the mean
    // radius whatever the random numbers. Each cloud's orbit is tipped
    // up to 45 degrees from the disk, evenly, which way and where on it from a fixed seed. The
    // seed's numbers are the same on every compiler; the standard distributions' aren't, so the
    // conversion to a fraction is written out
    std::mt19937 random(273);
    auto fraction = [&random] { return (static_cast<double>(random()) + 0.5) / 4294967296.0; };
    const double halfOpening = quasar::BLR_HALF_OPENING_DEG * units::DEG;
    for (std::size_t k = 0; k < QUASAR_CLOUDS; ++k) {
        const double quantile = (static_cast<double>(k) + 0.5) / static_cast<double>(QUASAR_CLOUDS);
        const double spread = std::min(-std::log(1.0 - quantile), 4.0);
        const double r = meanRadius * (quasar::BLR_INNER_FRACTION + (1.0 - quasar::BLR_INNER_FRACTION) * spread);
        const double tilt = (2.0 * fraction() - 1.0) * halfOpening;
        const double lean = 2.0 * units::PI * fraction();  // which way the orbit is tipped
        const double phase = 2.0 * units::PI * fraction();  // where on it the cloud starts
        // The orbit's axis is the disk's tipped by tilt toward lean. u lies in the orbit and in the
        // plane of the two axes, and w = n x u, so the cloud goes round the same way as the disk
        const Vector3D leanDir = across * std::cos(lean) + across2 * std::sin(lean);
        const Vector3D n = axis * std::cos(tilt) + leanDir * std::sin(tilt);
        const Vector3D u = leanDir * std::cos(tilt) - axis * std::sin(tilt);
        const Vector3D w = n.cross(u);
        const Vector3D position = (u * std::cos(phase) + w * std::sin(phase)) * r;
        const Vector3D velocity =
            (u * -std::sin(phase) + w * std::cos(phase)) * circularSpeed(quasar::MASS, r, relativity);
        // Glowing hydrogen's color. GRAVITY saw these clouds in Paschen-alpha, in the infrared
        s.bodies.emplace_back("", "Broad-line region gas cloud", 0.0, 0.0, Rgb{255, 118, 150}, position, velocity);
    }
    return s;
}

// Gargantua and Miller's planet, from Kip Thorne's The Science of Interstellar (docs/gargantua.md).
// Gargantua spins round the z axis. Miller's planet is on the circular orbit in its equator whose clock
// runs 61,362 times slow, worked out from the time rather than stepped: at 1.00004 GM/c^2 Newton's
// gravity fails completely
constexpr double GARGANTUA_VIEW_TILT = 10.0;  // degrees above the disk the camera starts out looking from

Scenario gargantua() {
    const double unitAU = kerr::lengthAU(kerr::MASS);     // GM/c^2: 0.987 AU
    const double unitDays = kerr::timeDays(kerr::MASS);   // GM/c^3: 492.5 s
    Scenario s;
    s.step = 30.0 / units::SECONDS_PER_DAY;  // 30 s: Miller's planet goes round in 1.7 hours
    s.hasCalendar = false;
    s.viewRadius = 12.0 * unitAU;
    s.timeScale = 600.0 / units::SECONDS_PER_DAY;  // 10 minutes a second: Miller's planet goes round in 10 s
    const double tilt = GARGANTUA_VIEW_TILT * units::DEG;
    s.lookDirection = Vector3D(0.0, std::cos(tilt), -std::sin(tilt));

    // The sidebar stops spin at 0.998, so Gargantua's is set here, with the horizon it gives:
    // 1.00000014 GM/c^2, where a hole that didn't spin would have 2
    Body hole = Body::blackHole(kerr::NAME, "Supermassive black hole, spinning almost as fast as possible", kerr::MASS,
                                0.0, Vector3D(0.0, 0.0, 1.0), Vector3D(), Vector3D());
    hole.spin = 1.0 - kerr::SPIN_SHORTFALL;
    hole.radius = kerr::horizon(kerr::SPIN_SHORTFALL) * unitAU;
    s.bodies.push_back(hole);

    // Miller's planet. Its mass and size aren't given, so it weighs nothing and is drawn as a marker
    const double r = kerr::radiusForClockRate(1.0 / kerr::MILLER_SLOWDOWN, kerr::SPIN_SHORTFALL);
    Body miller(kerr::MILLER, "Ocean planet from Interstellar", 0.0, 0.0, Rgb{110, 160, 200}, Vector3D(), Vector3D());
    PinnedOrbit orbit;
    orbit.x = Vector3D(1.0, 0.0, 0.0);
    orbit.y = Vector3D(0.0, 1.0, 0.0);  // round the same way as Gargantua spins
    orbit.radius = r * unitAU;
    orbit.rate = kerr::orbitAngularSpeed(r, kerr::SPIN_SHORTFALL) / unitDays;
    orbit.clockRate = kerr::orbitClockRate(r, kerr::SPIN_SHORTFALL);
    miller.pinned = orbit;
    s.bodies.push_back(miller);
    return s;
}

Scenario emptySpace() {
    Scenario s;
    s.step = 0.1;
    s.hasCalendar = false;
    s.viewRadius = 2.0;
    s.timeScale = 30.0;
    return s;
}

} // namespace

// The members are set in the order they're declared in Presets.hpp, speed first, whatever
// order the list below is written in. The positions and velocities use speed, so it has to come first
CircularPair::CircularPair(double mass1, double mass2, double separation, double relativity)
    : speed(circularSpeed(mass1 + mass2, separation, relativity)) {
    // Each body sits away from the center of mass by its share of the separation, and moves
    // by the same share of the speed
    const double total = mass1 + mass2;
    const double share1 = mass2 / total, share2 = mass1 / total;
    position1 = Vector3D(-separation * share1, 0.0);
    position2 = Vector3D(separation * share2, 0.0);
    velocity1 = Vector3D(0.0, -speed * share1);
    velocity2 = Vector3D(0.0, speed * share2);
}

Scenario makeScenario(Preset preset, const SolarSnapshot* snapshot, double relativity) {
    switch (preset) {
    case Preset::SolarSystem: return solarSystem(snapshot);
    case Preset::AlphaCentauri: return alphaCentauri();
    case Preset::GalacticCenter: return sgrAStars();
    case Preset::NeutronStarMerger: return neutronStarMerger(relativity);
    case Preset::Quasar: return quasar3C273(relativity);
    case Preset::Gargantua: return gargantua();
    case Preset::Empty: return emptySpace();
    }
    return emptySpace();
}

} // namespace emma
