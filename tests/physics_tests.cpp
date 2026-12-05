// Tests for the physics engine.
// Run them all:  ctest --test-dir build -C Release --output-on-failure
// Run one:       build/Release/physics_tests earth_year

#include "emma/BlackHole.hpp"
#include "emma/Body.hpp"
#include "emma/Calendar.hpp"
#include "emma/Clock.hpp"
#include "emma/Constants.hpp"
#include "emma/FrameDragging.hpp"
#include "emma/Galaxy.hpp"
#include "emma/GalaxyModel.hpp"
#include "emma/GravitationalWaves.hpp"
#include "emma/Gravity.hpp"
#include "emma/Horizons.hpp"
#include "emma/IAS15Integrator.hpp"
#include "emma/Kerr.hpp"
#include "emma/KerrRay.hpp"
#include "emma/NeutronStar.hpp"
#include "emma/Octree.hpp"
#include "emma/Quasar.hpp"
#include "emma/Simulation.hpp"
#include "emma/Spin.hpp"
#include "emma/VerletIntegrator.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <random>
#include <string>
#include <vector>

using namespace emma;

namespace {

int failures = 0;

#define CHECK(condition, ...)                \
    do {                                     \
        if (!(condition)) {                  \
            std::printf("  FAILED: ");       \
            std::printf(__VA_ARGS__);        \
            std::printf("\n");               \
            ++failures;                      \
        }                                    \
    } while (0)

const Body& find(const Simulation& sim, const char* name) {
    for (const Body& b : sim.getBodies())
        if (b.name == name) return b;
    std::printf("  FAILED: no body named %s\n", name);
    std::exit(1);
}

double relative(double value, double reference) {
    return std::abs((value - reference) / reference);
}

double relative(const Vector3D& value, const Vector3D& reference) {
    return (value - reference).magnitude() / reference.magnitude();
}

// ---------------------------------------------------------------------------

void testCalendar() {
    CHECK(calendar::date(units::J2000_JD) == "2000-01-01", "J2000 is %s", calendar::date(units::J2000_JD).c_str());
    CHECK(calendar::date(2451603.5) == "2000-02-29", "leap day came out as %s", calendar::date(2451603.5).c_str());
    CHECK(calendar::date(2461353.5) == "2026-11-09", "JD 2461353.5 is %s", calendar::date(2461353.5).c_str());
    CHECK(calendar::date(2461353.5 + 0.999) == "2026-11-09", "late in the day rolled over to the next date");
    CHECK(calendar::startOfDay(2461353.5 + 0.7) == 2461353.5, "start of day is %.3f",
          calendar::startOfDay(2461353.5 + 0.7));
}

void testHorizonsParse() {
    // A shortened Horizons reply
    const std::string reply =
        "API VERSION: 1.2\n"
        "API SOURCE: NASA/JPL Horizons API\n\n"
        "*******************************************************************************\n"
        "$$SOE\n"
        "2461353.500000000, A.D. 2026-Nov-09 00:00:00.0000,  6.123456789012345E-01,  7.654321098765432E-01, "
        "-3.123456789012345E-05, -1.345678901234567E-02,  1.098765432109876E-02,  2.345678901234567E-07,\n"
        "$$EOE\n";
    Vector3D p, v;
    std::string error;
    const bool ok = horizons::parseStateVector(reply, p, v, error);
    CHECK(ok, "parse failed: %s", error.c_str());
    CHECK(p.x == 6.123456789012345E-01 && p.y == 7.654321098765432E-01, "position %.15g, %.15g", p.x, p.y);
    CHECK(v.x == -1.345678901234567E-02 && v.y == 1.098765432109876E-02, "velocity %.15g, %.15g", v.x, v.y);
    CHECK(p.z == -3.123456789012345E-05 && v.z == 2.345678901234567E-07, "z %.15g, vz %.15g", p.z, v.z);

    // An error reply: its message should come through
    const std::string failure = "API VERSION: 1.2\nAPI SOURCE: NASA/JPL Horizons API\n\n"
                                "    No ephemeris for target \"Foo\" after A.D. 2200-JAN-01\n";
    error.clear();
    CHECK(!horizons::parseStateVector(failure, p, v, error), "accepted a reply without a table");
    CHECK(error.find("No ephemeris") != std::string::npos, "error message lost: '%s'", error.c_str());

    const std::string url = horizons::requestUrl("399", 2461353.5);
    CHECK(url.find("COMMAND=%27399%27") != std::string::npos, "bad request: %s", url.c_str());
    CHECK(url.find("OUT_UNITS=%27AU-D%27") != std::string::npos, "request not in AU and days: %s", url.c_str());
}

void testHorizonsReply() {
    // A good reply, with escaped characters to unpack
    const std::string good =
        "{\"signature\":{\"source\":\"NASA/JPL Horizons API\",\"version\":\"1.2\"},"
        "\"result\":\"Target body name: Sun (10)\\n$$SOE\\n"
        "2461355.500000000, A.D. 2026-Nov-11 00:00:00.0000, 1.0E-03, -2.0E-03, 0.0, 3.0E-06, 4.0E-06, 0.0,\\n"
        "$$EOE\\nQuote: \\\"done\\\" \\u00e9\\n\"}";
    std::string output, error;
    CHECK(horizons::parseReply(good, 200, output, error), "rejected a good reply: %s", error.c_str());
    CHECK(output.find("$$SOE\n") != std::string::npos, "newlines not unescaped: %s", output.c_str());
    CHECK(output.find("\"done\"") != std::string::npos, "quotes not unescaped: %s", output.c_str());
    CHECK(output.find("\xC3\xA9") != std::string::npos, "\\u00e9 did not become UTF-8");
    Vector3D p, v;
    CHECK(horizons::parseStateVector(output, p, v, error) && p.x == 1.0E-03 && v.y == 4.0E-06,
          "table inside the JSON reply not read: %s", error.c_str());

    // An error message spread over several lines
    const std::string failed =
        "{\"signature\":{\"version\":\"1.2\"},\"error\":\" \\n"
        "Insufficient ephemeris data has been loaded to compute the state of 10 (SUN)\\n"
        "relative to 0 (SOLAR SYSTEM BARYCENTER).\\n\"}";
    error.clear();
    CHECK(!horizons::parseReply(failed, 200, output, error), "accepted a reply with an error field");
    CHECK(error.rfind("Insufficient ephemeris data", 0) == 0 && error.find("(SUN) relative") != std::string::npos,
          "error field not read and joined: '%s'", error.c_str());

    // Other kinds of error replies
    error.clear();
    CHECK(!horizons::parseReply("{\"message\":\"bad TLIST value\"}", 400, output, error) && error == "bad TLIST value",
          "400 message: '%s'", error.c_str());
    error.clear();
    CHECK(!horizons::parseReply("<html>busy</html>", 503, output, error) && error.find("503") != std::string::npos,
          "503 reply: '%s'", error.c_str());

    // The request asks for JSON and a time span
    const std::string url = horizons::requestUrl("10", 2461355.5);
    CHECK(url.find("format=json") != std::string::npos, "request isn't JSON: %s", url.c_str());
    CHECK(url.find("START_TIME=%27JD2461355.500000%27") != std::string::npos && url.find("TLIST") == std::string::npos,
          "request should use START_TIME, not TLIST: %s", url.c_str());
}

void testJ2000Start() {
    // On 1 January 2000 Earth was 0.9833 AU from the Sun, at longitude 100.38 deg
    Simulation sim;
    sim.load(Preset::SolarSystem);
    const Vector3D r = find(sim, "Earth").position - find(sim, "Sun").position;
    const double distance = r.magnitude();
    double longitude = std::atan2(r.y, r.x) / units::DEG;
    if (longitude < 0.0) longitude += 360.0;
    std::printf("  Earth at J2000: %.5f AU from the Sun, longitude %.3f deg\n", distance, longitude);
    CHECK(std::abs(distance - 0.98331) < 1e-3, "distance %.5f AU, expected 0.98331", distance);
    CHECK(std::abs(longitude - 100.38) < 0.2, "longitude %.3f deg, expected 100.38", longitude);
}

void earthYear(Simulation& sim) {
    // Earth (with the Moon) should go once around the Sun in 365.2564 days
    sim.load(Preset::SolarSystem);
    auto angle = [&sim]() {
        const Body& earth = find(sim, "Earth");
        const Body& moon = find(sim, "Moon");
        const Vector3D pair = (earth.position * earth.mass + moon.position * moon.mass) / (earth.mass + moon.mass);
        const Vector3D r = pair - find(sim, "Sun").position;
        return std::atan2(r.y, r.x);
    };

    double previous = angle(), previousTime = sim.time(), travelled = 0.0, period = 0.0;
    while (sim.time() < 400.0) {
        sim.step();
        const double a = angle();
        double d = a - previous;
        if (d > units::PI) d -= 2.0 * units::PI;
        if (d < -units::PI) d += 2.0 * units::PI;
        if (travelled + d >= 2.0 * units::PI) {
            const double fraction = (2.0 * units::PI - travelled) / d;
            period = previousTime + fraction * (sim.time() - previousTime);
            break;
        }
        travelled += d;
        previous = a;
        previousTime = sim.time();
    }
    std::printf("  one orbit: %.4f days\n", period);
    CHECK(std::abs(period - 365.2564) < 0.05, "orbit took %.4f days, expected 365.2564", period);
}

void testEarthYear() {
    Simulation sim;
    earthYear(sim);
}

void testIas15EarthYear() {
    Simulation sim;
    sim.setIntegrator(std::make_unique<IAS15Integrator>());
    earthYear(sim);
}

void testConservation() {
    // Ten years of the solar system
    Simulation sim;
    sim.load(Preset::SolarSystem);
    const double e0 = sim.totalEnergy();
    const Vector3D l0 = sim.angularMomentum();
    const int steps = static_cast<int>(10.0 * units::DAYS_PER_YEAR / sim.timeStep());
    double worstEnergy = 0.0;
    int maxPieces = 1;
    for (int i = 0; i < steps; ++i) {
        sim.step();
        maxPieces = std::max(maxPieces, sim.lastSubstepCount());
        if (i % 100 == 0) worstEnergy = std::max(worstEnergy, relative(sim.totalEnergy(), e0));
    }
    const double momentum = relative(sim.angularMomentum(), l0);
    std::printf("  10 years: worst energy drift %.2e, angular momentum drift %.2e\n", worstEnergy, momentum);
    CHECK(worstEnergy < 1e-6, "energy drifted by %.2e", worstEnergy);
    CHECK(momentum < 1e-9, "angular momentum drifted by %.2e", momentum);
    CHECK(maxPieces == 1, "the planets needed split steps (%d pieces); the solar system should run unsplit",
          maxPieces);
    CHECK(sim.getBodyCount() == SOLAR_BODY_COUNT, "bodies merged: %zu left", sim.getBodyCount());
}

void testIas15Conservation() {
    // Ten years with IAS15: errors should be far smaller than Verlet's
    Simulation sim;
    sim.setIntegrator(std::make_unique<IAS15Integrator>());
    sim.load(Preset::SolarSystem);
    const double e0 = sim.totalEnergy();
    const Vector3D l0 = sim.angularMomentum();
    const int steps = static_cast<int>(10.0 * units::DAYS_PER_YEAR / sim.timeStep());
    double worstEnergy = 0.0;
    for (int i = 0; i < steps; ++i) {
        sim.step();
        if (i % 100 == 0) worstEnergy = std::max(worstEnergy, relative(sim.totalEnergy(), e0));
    }
    const double momentum = relative(sim.angularMomentum(), l0);
    std::printf("  10 years with IAS15: worst energy drift %.2e, angular momentum drift %.2e\n", worstEnergy,
                momentum);
    CHECK(worstEnergy < 1e-10, "energy drifted by %.2e", worstEnergy);
    CHECK(momentum < 1e-10, "angular momentum drifted by %.2e", momentum);
    CHECK(sim.getBodyCount() == SOLAR_BODY_COUNT, "bodies merged: %zu left", sim.getBodyCount());
}

void closePass(Simulation& sim, double tolerance) {
    // Two Earth-mass bodies narrowly miss each other
    sim.load(Preset::Empty);
    const double m = units::EARTH_MASS;
    const double v = 2.0 * units::KMS_TO_AU_PER_DAY;  // each, so 4 km/s apart
    const double b = 4.3e-4;                          // AU, offset between their paths
    sim.addBody(m, Vector3D(-0.01, 0.5 * b), Vector3D(v, 0.0));
    sim.addBody(m, Vector3D(0.01, -0.5 * b), Vector3D(-v, 0.0));

    auto pairEnergy = [&sim, m]() {  // the pair's orbital energy
        const auto& bodies = sim.getBodies();
        const Vector3D dv = bodies[1].velocity - bodies[0].velocity;
        const double r = (bodies[1].position - bodies[0].position).magnitude();
        return 0.5 * dv.lengthSquared() - units::G * 2.0 * m / r;
    };
    const double e0 = pairEnergy();
    int maxPieces = 1;
    while (sim.time() < 20.0 && sim.getBodyCount() == 2) {
        sim.step();
        maxPieces = std::max(maxPieces, sim.lastSubstepCount());
    }
    CHECK(sim.getBodyCount() == 2, "the bodies merged, they should have missed");
    if (sim.getBodyCount() != 2) return;
    const double change = relative(pairEnergy(), e0);
    std::printf("  close pass: steps split into up to %d pieces, energy change %.2e\n", maxPieces, change);
    CHECK(change < tolerance, "energy changed by %.2e through the pass", change);
    CHECK(maxPieces > 1, "the close pass wasn't split into smaller steps");
}

void testClosePass() {
    // Verlet should keep the energy within 1% through the pass
    Simulation sim;
    closePass(sim, 1e-2);
}

void testIas15ClosePass() {
    // IAS15 should be far more accurate
    Simulation sim;
    sim.setIntegrator(std::make_unique<IAS15Integrator>());
    closePass(sim, 1e-7);
}

void headOnMerge(Simulation& sim) {
    // Two bodies collide head-on. One body should be left, with both masses, at rest
    sim.load(Preset::Empty);
    const double m1 = units::EARTH_MASS, m2 = 0.5 * units::EARTH_MASS;
    const double v = 10.0 * units::KMS_TO_AU_PER_DAY;
    sim.addBody(m1, Vector3D(-0.002, 0.0), Vector3D(v, 0.0));
    sim.addBody(m2, Vector3D(0.002, 0.0), Vector3D(-2.0 * v, 0.0));
    const double centerX = (m1 * -0.002 + m2 * 0.002) / (m1 + m2);

    while (sim.time() < 5.0 && sim.getBodyCount() == 2) sim.step();
    CHECK(sim.getBodyCount() == 1, "%zu bodies left, expected a merge", sim.getBodyCount());
    if (sim.getBodyCount() != 1) return;
    const Body& merged = sim.getBodies()[0];
    CHECK(relative(merged.mass, m1 + m2) < 1e-12, "mass %.6e, expected %.6e", merged.mass, m1 + m2);
    CHECK(merged.velocity.magnitude() < 1e-9 * v, "merged body moves at %.2e AU/day, momentum was lost",
          merged.velocity.magnitude());
    CHECK(std::abs(merged.position.x - centerX) < 1e-9 && std::abs(merged.position.y) < 1e-9,
          "merged at %.3e, %.3e, expected %.3e, 0", merged.position.x, merged.position.y, centerX);
}

void testHeadOnMerge() {
    Simulation sim;
    headOnMerge(sim);
}

void testIas15HeadOnMerge() {
    Simulation sim;
    sim.setIntegrator(std::make_unique<IAS15Integrator>());
    headOnMerge(sim);
}

void testCrowdedClosePass() {
    // With many bodies, a close pass right after adding them should still split the step
    Simulation sim;
    sim.load(Preset::Empty);
    for (std::size_t i = 0; i < Simulation::DIRECT_LIMIT; ++i)
        sim.addBody(units::EARTH_MASS, Vector3D(10.0 + static_cast<double>(i), 0.0), Vector3D());
    // Two bodies about a day from meeting
    sim.addBody(units::EARTH_MASS, Vector3D(0.0, 0.0), Vector3D());
    sim.addBody(units::EARTH_MASS, Vector3D(0.01, 0.0), Vector3D(-0.01, 0.0005));
    sim.step();
    CHECK(sim.lastSubstepCount() > 1, "the first step with %zu bodies ran as %d piece(s)",
          sim.getBodyCount(), sim.lastSubstepCount());
}

void testIas15Guard() {
    // Too many bodies: IAS15 should switch to Verlet, and stay switched
    Simulation sim;
    sim.setIntegrator(std::make_unique<IAS15Integrator>());
    sim.load(Preset::Empty);
    for (std::size_t i = 0; i < Simulation::DIRECT_LIMIT; ++i)
        sim.addBody(units::EARTH_MASS, Vector3D(static_cast<double>(i), 0.0), Vector3D());
    CHECK(sim.getIntegrator().needsExactForces(), "IAS15 was dropped at %zu bodies", sim.getBodyCount());

    sim.addBody(units::EARTH_MASS, Vector3D(-1.0, 0.0), Vector3D());
    CHECK(!sim.getIntegrator().needsExactForces(), "IAS15 still runs with %zu bodies", sim.getBodyCount());

    sim.setIntegrator(std::make_unique<IAS15Integrator>());
    CHECK(!sim.getIntegrator().needsExactForces(), "IAS15 could be picked again with %zu bodies",
          sim.getBodyCount());
}

void testBarnesHut() {
    // The tree's forces against exact ones for 300 random bodies
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> coordinate(-10.0, 10.0), mass(1e-6, 1e-3);
    std::vector<Body> bodies;
    for (int i = 0; i < 300; ++i)
        bodies.emplace_back(mass(rng), Vector3D(coordinate(rng), coordinate(rng), coordinate(rng)), Vector3D());

    const double eps2 = Simulation::SOFTENING * Simulation::SOFTENING;
    Octree tree;
    tree.build(bodies);

    double worstExact = 0.0;
    std::vector<double> errors;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        Vector3D direct;
        for (std::size_t j = 0; j < bodies.size(); ++j) {
            if (j == i) continue;
            const Vector3D d = bodies[j].position - bodies[i].position;
            const double r2 = d.lengthSquared() + eps2;
            direct += d * (units::G * bodies[j].mass / (r2 * std::sqrt(r2)));
        }
        const double scale = direct.magnitude();
        worstExact = std::max(worstExact, (tree.acceleration(i, 0.0, eps2) - direct).magnitude() / scale);
        errors.push_back((tree.acceleration(i, Simulation::THETA, eps2) - direct).magnitude() / scale);
    }
    std::nth_element(errors.begin(), errors.begin() + static_cast<std::ptrdiff_t>(errors.size() / 2), errors.end());
    const double median = errors[errors.size() / 2];
    std::printf("  tree vs exact: %.1e with no approximation, median %.1e at theta %.1f\n", worstExact, median,
                Simulation::THETA);
    CHECK(worstExact < 1e-10, "the tree without approximation is off by %.2e", worstExact);
    CHECK(median < 1e-2, "median force error %.2e at the working opening angle", median);
}

int indexOf(const Simulation& sim, const char* name) {
    const auto& bodies = sim.getBodies();
    for (std::size_t i = 0; i < bodies.size(); ++i)
        if (bodies[i].name == name) return static_cast<int>(i);
    return -1;
}

void testDominantBody() {
    // Which body's gravity rules near each star
    Simulation binary;
    binary.load(Preset::AlphaCentauri);
    const int a = indexOf(binary, "Alpha Centauri A"), b = indexOf(binary, "Alpha Centauri B");
    const auto& stars = binary.getBodies();
    const int nearA = binary.dominantBody(stars[static_cast<std::size_t>(a)].position + Vector3D(0.5, 0.0));
    const int nearB = binary.dominantBody(stars[static_cast<std::size_t>(b)].position + Vector3D(0.5, 0.0));
    CHECK(nearA == a, "0.5 AU from A, body %d rules instead of A (%d)", nearA, a);
    CHECK(nearB == b, "0.5 AU from B, body %d rules instead of B (%d)", nearB, b);

    // In the solar system: Earth near Earth, the Sun between the planets
    Simulation solar;
    solar.load(Preset::SolarSystem);
    const int earth = indexOf(solar, "Earth"), sun = indexOf(solar, "Sun");
    const Vector3D nearEarth = solar.getBodies()[static_cast<std::size_t>(earth)].position + Vector3D(0.001, 0.0);
    CHECK(solar.dominantBody(nearEarth) == earth, "150,000 km from Earth, body %d rules instead of Earth",
          solar.dominantBody(nearEarth));
    CHECK(solar.dominantBody(Vector3D(0.0, 2.5)) == sun, "2.5 AU out, body %d rules instead of the Sun",
          solar.dominantBody(Vector3D(0.0, 2.5)));
}

void testTrailSmoothness() {
    // A planet on a circular orbit should leave a smooth trail
    Simulation sim;
    sim.load(Preset::AlphaCentauri);
    const Vector3D start = find(sim, "Alpha Centauri A").position + Vector3D(1.0, 0.0);
    sim.addBody(units::EARTH_MASS, start, sim.circularVelocity(start));
    while (sim.time() < 2.0 * units::DAYS_PER_YEAR) sim.step();

    CHECK(sim.getBodyCount() == 3, "%zu bodies, the planet merged", sim.getBodyCount());
    if (sim.getBodyCount() != 3) return;
    const Body& planet = sim.getBodies().back();
    const double distance = (planet.position - find(sim, "Alpha Centauri A").position).magnitude();
    CHECK(std::abs(distance - 1.0) < 0.3, "the planet is %.2f AU from A, its circular orbit failed", distance);

    double worst = 0.0;
    const auto& t = planet.trail;
    for (std::size_t k = 2; k < t.size(); ++k) {
        const Vector3D d1 = t[k - 1].position - t[k - 2].position, d2 = t[k].position - t[k - 1].position;
        const double c = d1.dot(d2) / (d1.magnitude() * d2.magnitude());
        worst = std::max(worst, std::acos(std::clamp(c, -1.0, 1.0)) / units::DEG);
    }
    std::printf("  trail: %zu points, sharpest bend %.2f deg\n", t.size(), worst);
    CHECK(t.size() > 100, "only %zu trail points in two orbits", t.size());
    CHECK(worst < 5.0, "the trail bends by %.1f deg at one point, it will look jagged", worst);

    bool ordered = true;
    for (std::size_t k = 1; k < t.size(); ++k) ordered = ordered && t[k].time > t[k - 1].time;
    CHECK(ordered && t.back().time <= sim.time(), "trail times run out of order or past the clock");
}

void testClock() {
    const double frame = 1.0 / 60.0;
    Simulation sim;
    sim.load(Preset::SolarSystem);
    CHECK(sim.hasCalendar(), "the solar system has no calendar");
    if (!sim.hasCalendar()) return;

    // One second at 10 days/s runs 10 days
    emma::Clock clock;
    clock.timeScale = 10.0;
    for (int i = 0; i < 60; ++i) clock.run(sim, frame);
    CHECK(std::abs(sim.time() - 10.0) < 0.15, "a second at 10 days/s ran %.3f days", sim.time());

    // Paused: nothing moves, except for a single step
    clock.paused = true;
    const double before = sim.time();
    clock.run(sim, frame);
    CHECK(sim.time() == before, "time moved while paused");
    clock.requestStep();
    clock.run(sim, frame);
    CHECK(sim.time() > before && clock.paused, "a step request didn't step and stay paused");

    // Real time catches up to now, even from a month behind
    sim.load(Preset::SolarSystem);
    clock = emma::Clock();
    clock.live = true;
    const double now = sim.epoch() + 30.25;
    for (int i = 0; i < 10; ++i) clock.run(sim, frame, now);
    const double lag = (now - (sim.epoch() + sim.time())) * units::SECONDS_PER_DAY;
    std::printf("  real time: %.6f s behind after catching up 30.25 days\n", lag);
    CHECK(std::abs(lag) < 1.0, "real time is %.3f s off the clock", lag);
    CHECK(sim.timeStep() < 1.0 / 86400.0, "the step is %.3g days, real time should step by fractions of a second",
          sim.timeStep());

    // Real time needs dates, so Alpha Centauri turns it off
    sim.load(Preset::AlphaCentauri);
    clock.run(sim, frame, now);
    CHECK(!clock.live, "real time stayed on without a calendar");

    // Run ahead of "now", then turn real time on: it waits, and says how far ahead it is
    sim.load(Preset::SolarSystem);
    clock = emma::Clock();
    clock.timeScale = 365.25;
    for (int i = 0; i < 60; ++i) clock.run(sim, frame, sim.epoch());
    clock.live = true;
    const double ahead = sim.time();
    const emma::Clock::Report waiting = clock.run(sim, frame, sim.epoch());
    CHECK(waiting.steps == 0 && relative(waiting.ahead, ahead) < 1e-9,
          "%.1f days ahead, real time took %d steps and reported %.1f days", ahead, waiting.steps, waiting.ahead);

    // Leaving real time, a slow speed moves at once instead of paying back the gap first
    clock.live = false;
    clock.timeScale = 0.375;  // 9 hours a second
    for (int i = 0; i < 2; ++i) clock.run(sim, frame, sim.epoch());
    CHECK(sim.time() > ahead, "after leaving real time, 9 hours a second didn't move");
}

double inclination(const Simulation& sim, const char* name, const char* around) {
    const Body& body = find(sim, name);
    const Body& host = find(sim, around);
    const Vector3D h = (body.position - host.position).cross(body.velocity - host.velocity);
    return std::acos(h.z / h.magnitude()) / units::DEG;
}

void testInclination() {
    Simulation sim;
    sim.load(Preset::SolarSystem);
    const double mercury = inclination(sim, "Mercury", "Sun");
    const double moon = inclination(sim, "Moon", "Earth");
    std::printf("  at J2000: Mercury %.5f deg, Moon %.5f deg\n", mercury, moon);
    CHECK(std::abs(mercury - 7.00498) < 1e-3, "Mercury's orbit is tilted %.5f deg, expected 7.00498", mercury);
    CHECK(std::abs(moon - 5.1454) < 1e-3, "the Moon's orbit is tilted %.5f deg, expected 5.1454", moon);

    while (sim.time() < 10.0 * units::DAYS_PER_YEAR) sim.step();
    const double later = inclination(sim, "Mercury", "Sun");
    std::printf("  after 10 years: Mercury %.5f deg\n", later);
    CHECK(std::abs(later - 7.00498) < 0.01, "Mercury's orbit tilted to %.5f deg in 10 years", later);
}

// How far a 3x3 matrix is from being a pure rotation
double rotationError(const double (&m)[3][3]) {
    double worst = 0.0;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            const double dot = m[i][0] * m[j][0] + m[i][1] * m[j][1] + m[i][2] * m[j][2];
            worst = std::max(worst, std::abs(dot - (i == j ? 1.0 : 0.0)));
        }
    }
    return worst;
}

void testGalacticFrame() {
    // The published table should be a rotation, which catches typos
    const double table = rotationError(galaxy::ICRS_TO_GALACTIC);
    const double straightened = rotationError(galaxy::eclipticToGalactic().m);
    std::printf("  the Hipparcos table is off a rotation by %.1e, the matrix EMMA uses by %.1e\n", table,
                straightened);
    CHECK(table < 1e-9, "the Hipparcos table isn't a rotation: off by %.2e", table);
    CHECK(straightened < 1e-14, "the ecliptic to Galactic matrix isn't a rotation: off by %.2e", straightened);

    const double ra = 192.85948 * units::DEG, dec = 27.12825 * units::DEG;
    const Vector3D poleEquatorial(std::cos(dec) * std::cos(ra), std::cos(dec) * std::sin(ra), std::sin(dec));
    const Vector3D pole = galaxy::fromEcliptic(galaxy::equatorialToEcliptic(poleEquatorial));
    CHECK((pole - Vector3D(0.0, 0.0, 1.0)).magnitude() < 1e-8, "the north Galactic pole lands at %.9f, %.9f, %.9f",
          pole.x, pole.y, pole.z);

    const Vector3D eclipticPole = galaxy::fromEcliptic(Vector3D(0.0, 0.0, 1.0));
    const double l = std::atan2(eclipticPole.y, eclipticPole.x) / units::DEG;
    const double b = std::asin(eclipticPole.z) / units::DEG;
    std::printf("  north ecliptic pole at l = %.3f, b = %.3f deg\n", l, b);
    CHECK(std::abs(l - 96.38) < 0.02 && std::abs(b - 29.81) < 0.02, "north ecliptic pole at l %.3f, b %.3f", l, b);

    const Vector3D v(0.3, -1.7, 2.9);
    const double moved = (galaxy::toEcliptic(galaxy::fromEcliptic(v)) - v).magnitude();
    CHECK(moved < 1e-12, "there and back moved the point by %.2e", moved);

    const Vector3D heading = galaxy::toEcliptic(galaxy::sunVelocityKms().normalized());
    const double tilt = std::asin(heading.z) / units::DEG;
    std::printf("  the Sun heads %.2f deg out of the ecliptic plane at %.1f km/s\n", tilt,
                galaxy::sunVelocityKms().magnitude());
    CHECK(tilt > 60.0 && tilt < 61.2, "the Sun heads %.2f deg out of the ecliptic, expected about 60.6", tilt);
}

// ---------------------------------------------------------------------------
// Black hole light. These use the same math as the shader

void testBlackHoleRadius() {
    const double rs = blackhole::schwarzschildRadiusAU(galaxy::SGR_A_MASS);
    const double sunKm = blackhole::schwarzschildRadiusAU(1.0) * units::KM_PER_AU;
    std::printf("  Sgr A*: Rs = %.5f AU (%.0f km); the Sun: %.4f km\n", rs, rs * units::KM_PER_AU, sunKm);
    CHECK(relative(rs, 0.084887) < 1e-4, "Sgr A*'s horizon is %.6f AU, expected 0.084887", rs);
    CHECK(relative(sunKm, 2.9533) < 1e-4, "the Sun's Schwarzschild radius is %.4f km, expected 2.9533", sunKm);
}

void testBlackHoleShadow() {
    // Rays aimed closer than 2.6 Rs fall in
    auto aim = [](double b) {
        blackhole::Ray ray = blackhole::startRay(Vector3D(-1000.0, b, 0.0), Vector3D(1.0, 0.0, 0.0));
        return blackhole::traceRay(ray, 1100.0);
    };
    CHECK(aim(2.5) == blackhole::RayEnd::Horizon, "a ray aimed 2.5 Rs off center didn't fall in");
    CHECK(aim(2.7) == blackhole::RayEnd::Escaped, "a ray aimed 2.7 Rs off center didn't escape");
}

void testBlackHolePhotonSphere() {
    // Light at 1.5 Rs goes around in a circle (checked for a quarter turn)
    blackhole::Ray ray = blackhole::startRay(Vector3D(blackhole::PHOTON_SPHERE, 0.0, 0.0), Vector3D(0.0, 1.0, 0.0));
    double worst = 0.0;
    for (int i = 0; i < 1000; ++i) {
        blackhole::stepRay(ray, blackhole::stepLength(ray.position.magnitude()));
        worst = std::max(worst, relative(ray.position.magnitude(), blackhole::PHOTON_SPHERE));
        if (std::atan2(ray.position.y, ray.position.x) >= 0.5 * units::PI) break;
    }
    std::printf("  over a quarter turn the radius strays by %.2e\n", worst);
    CHECK(worst < 0.02, "light on the photon sphere strayed %.2e from it in a quarter turn", worst);
}

void testBlackHoleBending() {
    // Light passing far away bends by the amount Einstein predicted
    const double b = 1000.0;
    blackhole::Ray ray = blackhole::startRay(Vector3D(-1e5, b, 0.0), Vector3D(1.0, 0.0, 0.0));
    const blackhole::RayEnd end = blackhole::traceRay(ray, 1.1e5);
    const double bend = std::atan2(-ray.velocity.y, ray.velocity.x);
    std::printf("  bent by %.4e rad at b = %.0f Rs, expected %.4e\n", bend, b, 2.0 / b);
    CHECK(end == blackhole::RayEnd::Escaped, "a ray passing 1000 Rs away didn't escape");
    CHECK(relative(bend, 2.0 / b) < 0.02, "a ray passing 1000 Rs away bent by %.4e, expected %.4e", bend, 2.0 / b);
}

void testBlackHoleDoppler() {
    // Gas at the disk's inner edge moves at half the speed of light
    const double v = blackhole::orbitSpeed(blackhole::ISCO);
    const double toward = blackhole::frequencyShift(blackhole::ISCO, v, 1.0, 1e12);
    const double away = blackhole::frequencyShift(blackhole::ISCO, v, -1.0, 1e12);
    std::printf("  at 3 Rs: speed %.3f c, shift %.4f toward the eye and %.4f away\n", v, toward, away);
    CHECK(relative(v, 0.5) < 1e-12, "the orbit speed at 3 Rs is %.6f c, expected 0.5", v);
    CHECK(relative(toward, std::sqrt(2.0)) < 1e-9, "gas moving toward the eye shifts by %.6f, expected 1.414214",
          toward);
    CHECK(relative(away, std::sqrt(2.0) / 3.0) < 1e-9, "gas moving away shifts by %.6f, expected 0.471405", away);
}

// ---------------------------------------------------------------------------
// Black holes as bodies

void testBlackHoleHorizon() {
    // Horizon size: Rs with no spin, 0.5316 Rs at the fastest spin
    const double m = 10.0;
    const double rs = blackhole::schwarzschildRadiusAU(m);
    const double fastest = blackhole::horizonRadiusAU(m, blackhole::MAX_SPIN) / rs;
    std::printf("  horizon at spin 0.998: %.4f Rs\n", fastest);
    CHECK(relative(blackhole::horizonRadiusAU(m, 0.0), rs) < 1e-15, "a hole that doesn't spin isn't Rs across");
    CHECK(std::abs(fastest - 0.531607) < 1e-6, "the horizon at spin 0.998 is %.6f Rs, expected 0.531607", fastest);
    CHECK(blackhole::horizonRadiusAU(m, 1.5) == blackhole::horizonRadiusAU(m, blackhole::MAX_SPIN),
          "a spin above 0.998 wasn't held at 0.998");

    const Body hole = Body::blackHole("", "", m, 0.5, Vector3D(0.0, 0.0, 2.0), Vector3D(), Vector3D());
    CHECK(hole.isBlackHole() && hole.spin == 0.5, "Body::blackHole didn't make a black hole with spin 0.5");
    CHECK(hole.radius == blackhole::horizonRadiusAU(m, 0.5), "a black hole's radius isn't its horizon");
    CHECK(relative(hole.spinAxis.magnitude(), 1.0) < 1e-15, "the spin axis wasn't normalized");
    CHECK(hole.description() == "Stellar-mass black hole", "10 Msun is described as '%s'", hole.description().c_str());
    CHECK(Body::describeBlackHole(4.3e6) == "Supermassive black hole", "Sgr A*'s mass isn't supermassive");
}

void testBlackHoleSwallow() {
    // A black hole swallows a heavier star and keeps its name and spin
    Simulation sim;
    sim.load(Preset::Empty);
    sim.addBody(Body::blackHole("Hole", "", 5.0, 0.5, Vector3D(0.0, 0.0, 1.0), Vector3D(-0.1, 0.0), Vector3D()));
    sim.addBody(20.0, Vector3D(0.1, 0.0), Vector3D());
    while (sim.time() < 5.0 && sim.getBodyCount() == 2) sim.step();
    CHECK(sim.getBodyCount() == 1, "%zu bodies left, the star should have fallen in", sim.getBodyCount());
    if (sim.getBodyCount() != 1) return;
    const Body& left = sim.getBodies()[0];
    CHECK(left.isBlackHole() && left.name == "Hole", "the star survived instead of the hole");
    CHECK(relative(left.mass, 25.0) < 1e-12 && left.spin == 0.5, "mass %.6f and spin %.3f, expected 25 and 0.5",
          left.mass, left.spin);
    CHECK(relative(left.radius, blackhole::horizonRadiusAU(25.0, 0.5)) < 1e-12,
          "the horizon didn't grow with the mass");
    CHECK(left.velocity.magnitude() < 1e-9, "the merged hole moves at %.2e AU/day, momentum was lost",
          left.velocity.magnitude());
}

// ---------------------------------------------------------------------------
// Neutron stars

void testNeutronStarBody() {
    const Body star = Body::neutronStar("", "", neutronstar::TYPICAL_MASS, Vector3D(), Vector3D());
    const double km = star.radius * units::KM_PER_AU;
    CHECK(star.isNeutronStar() && !star.isBlackHole(), "Body::neutronStar didn't make a neutron star");
    CHECK(std::abs(km - 12.0) < 1e-9, "a neutron star's radius is %.6f km, expected 12", km);
    CHECK(star.description() == "Neutron star", "a neutron star is described as '%s'", star.description().c_str());
    CHECK(!star.composition().empty() && !star.structure().empty(), "a neutron star's tooltip lines are empty");

    // Its color is the color table's hottest, as Body.hpp says
    const Rgb hot = Body::blackbody(40000.0);
    const Rgb c = Body::NEUTRON_STAR_COLOR;
    CHECK(hot.r == c.r && hot.g == c.g && hot.b == c.b, "blackbody(40000) is %d, %d, %d, the color is %d, %d, %d",
          hot.r, hot.g, hot.b, c.r, c.g, c.b);
}

void testNeutronStarGrows() {
    // A planet falls onto a neutron star. 1.4 Msun plus an Earth is under the maximum, so it
    // stays a neutron star, with its name and its 12 km radius
    Simulation sim;
    sim.load(Preset::Empty);
    sim.addBody(Body::neutronStar("Pulsar", "", 1.4, Vector3D(), Vector3D()));
    sim.addBody(units::EARTH_MASS, Vector3D(0.01, 0.0), Vector3D());
    while (sim.time() < 1.0 && sim.getBodyCount() == 2) sim.step();
    CHECK(sim.getBodyCount() == 1, "%zu bodies left, the planet should have fallen in", sim.getBodyCount());
    if (sim.getBodyCount() != 1) return;
    const Body& left = sim.getBodies()[0];
    CHECK(left.isNeutronStar() && left.name == "Pulsar", "the neutron star didn't survive as itself");
    CHECK(relative(left.mass, 1.4 + units::EARTH_MASS) < 1e-12, "mass %.9f, expected %.9f", left.mass,
          1.4 + units::EARTH_MASS);
    CHECK(left.radius == neutronstar::RADIUS_AU, "the radius changed to %.3f km", left.radius * units::KM_PER_AU);
}

void testNeutronStarCollapse() {
    // Two 1.4 Msun neutron stars make 2.8 Msun, more than one can hold up. A black hole is
    // left, with a horizon of 2.8 x 2.9533 km = 8.269 km
    Simulation sim;
    sim.load(Preset::Empty);
    sim.addBody(Body::neutronStar("A", "", 1.4, Vector3D(-0.1, 0.0), Vector3D()));
    sim.addBody(Body::neutronStar("B", "", 1.4, Vector3D(0.1, 0.0), Vector3D()));
    while (sim.time() < 5.0 && sim.getBodyCount() == 2) sim.step();
    CHECK(sim.getBodyCount() == 1, "%zu bodies left, the neutron stars should have merged", sim.getBodyCount());
    if (sim.getBodyCount() != 1) return;
    const Body& left = sim.getBodies()[0];
    const double km = left.radius * units::KM_PER_AU;
    std::printf("  two 1.4 Msun neutron stars left a '%s' with a %.3f km horizon\n", left.description().c_str(), km);
    CHECK(left.isBlackHole(), "the merged neutron stars didn't collapse into a black hole");
    CHECK(relative(left.mass, 2.8) < 1e-12, "mass %.6f, expected 2.8", left.mass);
    CHECK(relative(km, 8.269) < 1e-3, "the horizon is %.4f km, expected 8.269", km);
    CHECK(left.description() == "Stellar-mass black hole", "the remnant is described as '%s'",
          left.description().c_str());
    CHECK(left.velocity.magnitude() < 1e-9, "the remnant moves at %.2e AU/day, momentum was lost",
          left.velocity.magnitude());
}

void testNeutronStarApparentRadius() {
    // Seen from far away, a star of radius R looks R / sqrt(1 - Rs/R) in radius: the largest
    // impact parameter whose ray still hits it. For R = 3 Rs that's 3 / sqrt(2/3) = 3.674 Rs
    const double surface = 3.0;
    auto hits = [surface](double b) {
        blackhole::Ray ray = blackhole::startRay(Vector3D(-1000.0, b, 0.0), Vector3D(1.0, 0.0, 0.0));
        return blackhole::traceRay(ray, 1100.0, 600, surface) == blackhole::RayEnd::Surface;
    };

    // Halve the gap between a ray that hits and one that misses until it's far below a millionth of an Rs
    double lo = 0.0, hi = 10.0;
    CHECK(hits(lo) && !hits(hi), "a ray at the center should hit and one 10 Rs off should miss");
    for (int i = 0; i < 40; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (hits(mid)) lo = mid;
        else hi = mid;
    }
    const double expected = surface / std::sqrt(1.0 - 1.0 / surface);
    std::printf("  a 3 Rs star looks %.4f Rs in radius, expected %.4f\n", lo, expected);
    CHECK(relative(lo, expected) < 1e-2, "the apparent radius is %.4f Rs, expected %.4f", lo, expected);
}

// ---------------------------------------------------------------------------
// General relativity: orbits that turn

// An arrow pointing at the orbit's closest point, as long as its eccentricity
Vector3D eccentricityVector(const Body& host, const Body& b) {
    const double mu = units::G * (host.mass + b.mass);
    const Vector3D r = b.position - host.position, v = b.velocity - host.velocity;
    return (r * (v.lengthSquared() - mu / r.magnitude()) - v * r.dot(v)) / mu;
}

// An orbit at its closest or farthest point, where the turn is measured
struct Apsis {
    double time = 0.0;      // days
    Vector3D e;             // the eccentricity vector
    double distance = 0.0;  // AU
    double speed = 0.0;     // AU per day
};

// Runs until the star reaches its next closest (or farthest) point. False if it takes too long
bool nextApsis(Simulation& sim, const char* host, const char* star, bool pericenter, double maxDays, Apsis& out) {
    auto measure = [&](double& rv, Apsis& a) {
        const Body& h = find(sim, host);
        const Body& s = find(sim, star);
        const Vector3D r = s.position - h.position, v = s.velocity - h.velocity;
        rv = r.dot(v);
        a = Apsis{sim.time(), eccentricityVector(h, s), r.magnitude(), v.magnitude()};
    };
    double rv0 = 0.0, rv1 = 0.0;
    Apsis before, after;
    measure(rv0, before);
    const double end = sim.time() + maxDays;
    while (sim.time() < end) {
        sim.step();
        measure(rv1, after);
        if (pericenter ? (rv0 < 0.0 && rv1 >= 0.0) : (rv0 > 0.0 && rv1 <= 0.0)) {
            const double f = rv0 / (rv0 - rv1);
            out.time = before.time + (after.time - before.time) * f;
            out.e = before.e + (after.e - before.e) * f;
            out.distance = before.distance + (after.distance - before.distance) * f;
            out.speed = before.speed + (after.speed - before.speed) * f;
            return true;
        }
        rv0 = rv1;
        before = after;
    }
    return false;
}

// How far the orbit turned between two measurements, in radians
double turned(const Vector3D& e1, const Vector3D& e2, const Vector3D& h) {
    return std::atan2(e1.cross(e2).dot(h.normalized()), e1.dot(e2));
}

// How much relativity turns an orbit each lap
double relativisticTurn(double totalMass, double a, double e) {
    return 6.0 * units::PI * units::G * totalMass / (units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT * a * (1.0 - e * e));
}

constexpr double ARCSEC = units::DEG / 3600.0;
constexpr double ARCMIN = units::DEG / 60.0;

// How much Mercury's orbit turns in a century, with just the Sun and Mercury.
// Also returns relativity's prediction in predicted
double mercuryTurn(double relativity, double& predicted) {
    Simulation sim;
    sim.setIntegrator(std::make_unique<IAS15Integrator>());
    sim.load(Preset::Empty);
    sim.setRelativity(relativity);
    const double mSun = 1.0, mMercury = 1.0 / 6023597.4;
    const double a = 0.38709927, e = 0.20563593;
    const double rp = a * (1.0 - e), vp = std::sqrt(units::G * (mSun + mMercury) * (1.0 + e) / rp);
    sim.addBody(Body("Sun", "", mSun, units::SOLAR_RADIUS_AU, Rgb{}, Vector3D(), Vector3D()));
    sim.addBody(Body("Mercury", "", mMercury, 2439.7 / units::KM_PER_AU, Rgb{}, Vector3D(rp, 0.0), Vector3D(0.0, vp)));

    const Vector3D e0 = eccentricityVector(find(sim, "Sun"), find(sim, "Mercury"));  // starting at its closest
    Apsis last{0.0, e0, rp, vp};
    int laps = 0;
    Apsis next;
    while (last.time < 100.0 * units::DAYS_PER_YEAR && nextApsis(sim, "Sun", "Mercury", true, 100.0, next)) {
        last = next;
        ++laps;
    }
    const Vector3D h = Vector3D(rp, 0.0).cross(Vector3D(0.0, vp));
    const double century = 100.0 * units::DAYS_PER_YEAR / last.time;
    predicted = relativity * laps * relativisticTurn(mSun + mMercury, a, e) * century / ARCSEC;
    return turned(e0, last.e, h) * century / ARCSEC;
}

void testMercuryPrecession() {
    double predicted = 0.0, none = 0.0;
    const double withRelativity = mercuryTurn(1.0, predicted);
    const double newton = mercuryTurn(0.0, none);
    std::printf("  Mercury's perihelion turns %.3f\" a century, relativity predicts %.3f\" (observed: 43\")\n",
                withRelativity, predicted);
    std::printf("  with Newton's gravity alone it turns %.2e\"\n", newton);
    CHECK(std::abs(withRelativity - predicted) < 0.01 * predicted, "the perihelion turned %.3f\", expected %.3f\"",
          withRelativity, predicted);
    CHECK(std::abs(predicted - 42.98) < 0.05, "relativity's prediction is %.3f\", expected 42.98\"", predicted);
    CHECK(std::abs(newton) < 0.01 * predicted, "without relativity the perihelion still turned %.3f\"", newton);
}

// Runs S2's orbit: its 2018 close pass, then how much the orbit turns over one lap
struct S2Run {
    bool ok = false;
    double epoch = 0.0;      // Julian day at time 0
    Apsis pericenter;
    double turn = 0.0;       // radians
    double predicted = 0.0;  // radians
    double energyDrift = 0.0;
};

S2Run runS2(std::unique_ptr<Integrator> integrator, double relativity) {
    Simulation sim;
    sim.setIntegrator(std::move(integrator));
    sim.load(Preset::GalacticCenter);
    sim.setRelativity(relativity);
    const double e0 = sim.totalEnergy();
    S2Run run;
    run.epoch = sim.epoch();
    Apsis first, second;
    run.ok = nextApsis(sim, "Sgr A*", "S2", true, 3.0 * units::DAYS_PER_YEAR, run.pericenter) &&
             nextApsis(sim, "Sgr A*", "S2", false, 20.0 * units::DAYS_PER_YEAR, first) &&
             nextApsis(sim, "Sgr A*", "S2", false, 20.0 * units::DAYS_PER_YEAR, second);
    if (!run.ok) return run;
    run.energyDrift = relative(sim.totalEnergy(), e0);
    const Body& hole = find(sim, "Sgr A*");
    const Body& s2 = find(sim, "S2");
    const Vector3D h = (s2.position - hole.position).cross(s2.velocity - hole.velocity);
    run.turn = turned(first.e, second.e, h);
    const double e = first.e.magnitude(), a = first.distance / (1.0 + e);
    run.predicted = relativity * relativisticTurn(hole.mass + s2.mass, a, e);
    return run;
}

void testS2Precession() {
    // S2's 2018 close pass and its orbit's turn, against GRAVITY's measurements
    const S2Run ias15 = runS2(std::make_unique<IAS15Integrator>(), 1.0);
    CHECK(ias15.ok, "S2 didn't pass pericenter and two apocenters");
    if (!ias15.ok) return;
    const double year = 2000.0 + (ias15.epoch + ias15.pericenter.time - units::J2000_JD) / units::DAYS_PER_YEAR;
    const double kms = ias15.pericenter.speed / units::KMS_TO_AU_PER_DAY;
    std::printf("  S2 at pericenter: %.4f, %.1f AU from Sgr A* at %.0f km/s\n", year, ias15.pericenter.distance, kms);
    CHECK(std::abs(year - 2018.3789) < 0.01, "S2 passed pericenter in %.4f, expected 2018.3789", year);
    const double peri = 0.12495 * 8277.0 * (1.0 - 0.88441);
    CHECK(relative(ias15.pericenter.distance, peri) < 0.02, "S2 passed %.1f AU from Sgr A*, expected %.1f",
          ias15.pericenter.distance, peri);
    CHECK(kms > 7500.0 && kms < 7900.0, "S2 passed pericenter at %.0f km/s, expected about 7,700", kms);

    std::printf("  IAS15: S2's orbit turns %.3f' a lap, relativity predicts %.3f' (GRAVITY: 12.1')\n",
                ias15.turn / ARCMIN, ias15.predicted / ARCMIN);
    CHECK(std::abs(ias15.turn - ias15.predicted) < 0.01 * ias15.predicted, "S2's orbit turned %.3f', expected %.3f'",
          ias15.turn / ARCMIN, ias15.predicted / ARCMIN);
    std::printf("  energy drift over 25 years with relativity: %.2e\n", ias15.energyDrift);
    CHECK(ias15.energyDrift < 1e-10, "energy drifted by %.2e over 25 years with relativity", ias15.energyDrift);

    const S2Run newton = runS2(std::make_unique<IAS15Integrator>(), 0.0);
    std::printf("  IAS15 with Newton's gravity alone: %.4f'\n", newton.turn / ARCMIN);
    CHECK(newton.ok && std::abs(newton.turn) < 0.01 * ias15.predicted, "without relativity S2's orbit turned %.3f'",
          newton.turn / ARCMIN);

    // Verlet for comparison: its own errors turn the orbit too. Printed, not checked
    const S2Run verlet = runS2(std::make_unique<VerletIntegrator>(), 1.0);
    const S2Run verletNewton = runS2(std::make_unique<VerletIntegrator>(), 0.0);
    if (verlet.ok && verletNewton.ok)
        std::printf("  Verlet: %.3f' with relativity, %.3f' without: its own error is %.0f%% of relativity's turn\n",
                    verlet.turn / ARCMIN, verletNewton.turn / ARCMIN,
                    100.0 * std::abs(verletNewton.turn) / ias15.predicted);
}

// ---------------------------------------------------------------------------
// Which way the bodies point, for drawing their surfaces

void testBodySpin() {
    const spin::Model* earth = spin::find("Earth");
    const spin::Model* moon = spin::find("Moon");
    const spin::Model* saturn = spin::find("Saturn");
    CHECK(earth && moon && saturn, "a spin model is missing");
    if (!earth || !moon || !saturn) return;
    CHECK(spin::find("Alpha Centauri A") == nullptr, "a body without a model found one");

    // Greenwich should point the right way on 1 January 2000
    const spin::Axes q = spin::equatorialAxes(*earth, units::J2000_JD);
    double greenwich = std::atan2(q.x.y, q.x.x) / units::DEG;
    if (greenwich < 0.0) greenwich += 360.0;
    std::printf("  Greenwich at right ascension %.4f deg at J2000\n", greenwich);
    CHECK(std::abs(greenwich - 280.147) < 1e-6, "Greenwich points to right ascension %.6f, expected 280.147",
          greenwich);

    // Axis tilts: Earth 23.44 degrees, Saturn 28.05, the Moon about 1.5
    auto tilt = [](const spin::Model& m) {
        return std::acos(spin::eclipticAxes(m, units::J2000_JD).z.z) / units::DEG;
    };
    std::printf("  tilts: Earth %.3f, Saturn %.3f, Moon %.3f deg\n", tilt(*earth), tilt(*saturn), tilt(*moon));
    CHECK(std::abs(tilt(*earth) - 23.4393) < 1e-3, "Earth's axis tilts %.4f deg, expected 23.4393", tilt(*earth));
    CHECK(std::abs(tilt(*saturn) - 28.05) < 0.1, "Saturn's axis tilts %.3f deg, expected about 28.05", tilt(*saturn));
    CHECK(tilt(*moon) > 1.4 && tilt(*moon) < 1.7, "the Moon's axis tilts %.3f deg, expected about 1.5", tilt(*moon));

    // The axes stay accurate after years of spinning
    for (const char* name : {"Earth", "Moon", "Mars", "Jupiter", "Neptune"}) {
        const spin::Axes a = spin::eclipticAxes(*spin::find(name), units::J2000_JD + 9000.5);
        double worst = 0.0;
        for (const Vector3D& v : {a.x, a.y, a.z}) worst = std::max(worst, std::abs(v.magnitude() - 1.0));
        worst = std::max({worst, std::abs(a.x.dot(a.y)), std::abs(a.y.dot(a.z)), std::abs(a.z.dot(a.x))});
        CHECK(worst < 1e-12, "%s's axes are off a rotation by %.2e", name, worst);
    }
}

// ---------------------------------------------------------------------------
// Neutron star mergers: softening, the starting orbit, and gravitational waves

// How far apart the merger scene's two stars are
double pairSeparation(const Simulation& sim) {
    const auto& bodies = sim.getBodies();
    return (bodies[1].position - bodies[0].position).magnitude();
}

void testPairSoftening() {
    // Two neutron stars are softened by 1% of 24 km. A pair with a planet in it, or with no
    // radii at all, keeps the full 15 km
    const Body star = Body::neutronStar("", "", neutronstar::TYPICAL_MASS, Vector3D(), Vector3D());
    const Body planet(units::EARTH_MASS, Vector3D(), Vector3D());
    const double stars = std::sqrt(Gravity::softening2(star, star)) * units::KM_PER_AU;
    const double withPlanet = std::sqrt(Gravity::softening2(star, planet)) * units::KM_PER_AU;
    const double none = std::sqrt(Gravity::softening2(0.0, 0.0)) * units::KM_PER_AU;
    const double full = Gravity::SOFTENING * units::KM_PER_AU;
    std::printf("  softening: %.3f km for two neutron stars, %.2f km with a planet, %.2f km with no radii\n", stars,
                withPlanet, none);
    CHECK(std::abs(stars - 0.24) < 1e-9, "two neutron stars are softened by %.6f km, expected 0.24", stars);
    CHECK(relative(withPlanet, full) < 1e-12, "a neutron star and a planet are softened by %.3f km, expected %.3f",
          withPlanet, full);
    CHECK(relative(none, full) < 1e-12, "bodies with no radius are softened by %.3f km, expected %.3f", none, full);

    // Touching, 24 km apart, their pull is weakened by under 0.02%
    const double r = 2.0 * neutronstar::RADIUS_AU;
    const double weakening = 1.0 - std::pow(r * r / (r * r + Gravity::softening2(star, star)), 1.5);
    std::printf("  touching, their pull is %.4f%% weaker than Newton's\n", 100.0 * weakening);
    CHECK(weakening < 2e-4, "touching neutron stars pull %.4f%% too weakly", 100.0 * weakening);
}

void testCircularPair() {
    // With no gravitational waves, the merger scene's pair should stay 100 km apart for 10
    // orbits, with relativity's extra pull and without it. The softening, which CircularPair
    // leaves out, makes it wobble by about 2e-5
    for (const double relativity : {0.0, 1.0}) {
        Simulation sim;
        sim.setIntegrator(std::make_unique<IAS15Integrator>());
        sim.setRelativity(relativity);
        sim.setRadiation(0.0);
        sim.load(Preset::NeutronStarMerger);
        CHECK(sim.getBodyCount() == 2, "the merger scene has %zu bodies, expected 2", sim.getBodyCount());
        if (sim.getBodyCount() != 2) return;
        const double start = pairSeparation(sim);
        const CircularPair pair(sim.getBodies()[0].mass, sim.getBodies()[1].mass, start, relativity);
        const double period = 2.0 * units::PI * start / pair.speed;
        double worst = 0.0;
        while (sim.time() < 10.0 * period) {
            sim.step();
            worst = std::max(worst, relative(pairSeparation(sim), start));
        }
        std::printf("  relativity %.0f: 10 orbits of %.2f ms at %.4f c, the separation strays by %.1e\n", relativity,
                    period * units::SECONDS_PER_DAY * 1e3, pair.speed / units::SPEED_OF_LIGHT, worst);
        CHECK(std::abs(start * units::KM_PER_AU - 100.0) < 1e-9, "the pair starts %.6f km apart, expected 100",
              start * units::KM_PER_AU);
        CHECK(worst < 1e-4, "with relativity %.0f the separation strayed by %.2e in 10 orbits", relativity, worst);
    }
}

void testPetersInspiral() {
    // Newton's gravity plus the waves' pull: GW170817's pair should shrink from 100 km to 50 km
    // in the time Peters' formula gives, tau(100 km) - tau(50 km) = 0.3748 s
    Simulation sim;
    sim.setIntegrator(std::make_unique<IAS15Integrator>());
    sim.setRelativity(0.0);
    sim.setRadiation(1.0);
    sim.load(Preset::NeutronStarMerger);
    const double m1 = sim.getBodies()[0].mass, m2 = sim.getBodies()[1].mass;
    const double a0 = pairSeparation(sim), a1 = 0.5 * a0;
    const double expected = gw::mergerTime(m1, m2, a0) - gw::mergerTime(m1, m2, a1);
    const double e0 = sim.totalEnergy();

    double previous = a0, previousTime = 0.0, reached = -1.0;
    while (sim.time() < 2.0 * expected && sim.getBodyCount() == 2) {
        sim.step();
        const double now = pairSeparation(sim);
        if (now <= a1) {
            reached = previousTime + (sim.time() - previousTime) * (previous - a1) / (previous - now);
            break;
        }
        previous = now;
        previousTime = sim.time();
    }
    const double seconds = reached * units::SECONDS_PER_DAY, peters = expected * units::SECONDS_PER_DAY;
    std::printf("  100 km to 50 km in %.4f s, Peters' formula gives %.4f s\n", seconds, peters);
    CHECK(std::abs(peters - 0.3748) < 0.001, "Peters' formula gives %.4f s, expected 0.3748", peters);
    CHECK(reached > 0.0, "the pair didn't reach 50 km");
    if (reached <= 0.0) return;
    CHECK(relative(seconds, peters) < 0.01, "the pair took %.4f s, Peters' formula gives %.4f s", seconds, peters);

    // What the waves carried away, added back, keeps the total. Printed with its sign: above 0
    // means more was counted as carried off than the orbit lost
    const double fell = relative(sim.totalEnergy(), e0);
    const double kept = (sim.totalEnergy() + sim.radiatedEnergy() - e0) / std::abs(e0);
    std::printf("  the orbit's energy changed by %.0f%%; with the waves' share added back, by %+.1e\n",
                100.0 * fell, kept);
    CHECK(std::abs(kept) < 1e-6, "the energy with the waves' share added back drifted by %+.2e", kept);
}

void testGw170817Band() {
    // LIGO heard GW170817 for about 100 s from 24 Hz (Abbott et al. 2017). Peters' formula, from
    // where Kepler's law puts the pair at 24 Hz, should agree. 1.46 and 1.27 Msun should give
    // GWTC-1's chirp mass, 1.186
    const double m1 = 1.46, m2 = 1.27;
    const double a = gw::separationAt(m1 + m2, 24.0);
    const double km = a * units::KM_PER_AU;
    const double seconds = gw::mergerTime(m1, m2, a) * units::SECONDS_PER_DAY;
    const double chirp = gw::chirpMass(m1, m2);
    std::printf("  at 24 Hz the stars are %.1f km apart and %.1f s from merging; chirp mass %.4f\n", km, seconds,
                chirp);
    CHECK(std::abs(km - 399.4) < 1.0, "at 24 Hz the stars are %.1f km apart, expected 399.4", km);
    CHECK(relative(seconds, 100.0) < 0.05, "Peters' formula gives %.1f s from 24 Hz, LIGO heard about 100", seconds);
    CHECK(relative(chirp, 1.186) < 0.002, "the chirp mass is %.4f, expected 1.186", chirp);
}

void testNeutronStarFieldLines() {
    // The light cylinder is 47,700 km for each second of spin (arXiv:2610.15779). The first
    // pulsar, 1.337 s, has its open field lines start 0.79 degrees from its poles at 12 km
    const double perSecond = neutronstar::lightCylinderKm(1.0);
    const double cap = neutronstar::polarCapAngle(neutronstar::RADIUS_KM, 1.337) / units::DEG;
    std::printf("  light cylinder %.0f km per second of spin; the first pulsar's caps reach %.3f deg\n", perSecond,
                cap);
    CHECK(relative(perSecond, 47700.0) < 1e-3, "the light cylinder is %.0f km per second, expected 47,700",
          perSecond);
    CHECK(std::abs(cap - 0.786) < 0.005, "the first pulsar's caps reach %.4f deg, expected 0.786", cap);

    // A line leaving the surface 25 degrees from the axis reaches 5.6 radii, comes back down to
    // the surface, and keeps r / sin^2(theta) the same all along
    const Vector3D axis = Vector3D(1.0, 2.0, 2.0).normalized();
    const Vector3D across = axis.cross(Vector3D(0.0, 0.0, 1.0)).normalized();
    const double foot = 25.0 * units::DEG;
    const double lambda = 1.0 / (std::sin(foot) * std::sin(foot));
    const double start = neutronstar::fieldLinePoint(axis, across, lambda, foot, 1.0).magnitude();
    const double end = neutronstar::fieldLinePoint(axis, across, lambda, units::PI - foot, 1.0).magnitude();
    double worst = 0.0;
    for (int k = 0; k <= 20; ++k) {
        const double theta = foot + (units::PI - 2.0 * foot) * k / 20.0;
        const Vector3D p = neutronstar::fieldLinePoint(axis, across, lambda, theta, 1.0);
        const double angle = std::acos(std::clamp(p.dot(axis) / p.magnitude(), -1.0, 1.0));
        worst = std::max(worst, relative(p.magnitude() / (std::sin(angle) * std::sin(angle)), lambda));
    }
    std::printf("  a line from 25 deg reaches %.3f radii; r / sin^2 strays by %.1e along it\n", lambda, worst);
    CHECK(std::abs(lambda - 5.599) < 0.001, "a line from 25 deg reaches %.4f radii, expected 5.599", lambda);
    CHECK(std::abs(start - 1.0) < 1e-12 && std::abs(end - 1.0) < 1e-12,
          "the line's ends are %.15f and %.15f radii out, expected 1", start, end);
    CHECK(worst < 1e-9, "r / sin^2(theta) strays by %.2e along the line", worst);
}

void testNeutronStarMerger() {
    // The scene as the app starts it: Verlet, relativity and the waves on. The pair spirals in
    // and leaves a 2.73 Msun black hole. Relativity's extra pull makes the orbit drain faster,
    // so the stars touch before Peters' formula says they would
    Simulation sim;
    sim.load(Preset::NeutronStarMerger);
    const double m1 = sim.getBodies()[0].mass, m2 = sim.getBodies()[1].mass;
    const double contact = 2.0 * neutronstar::RADIUS_AU;
    const double peters = gw::mergerTime(m1, m2, pairSeparation(sim)) - gw::mergerTime(m1, m2, contact);
    while (sim.time() < 2.0 * peters && sim.getBodyCount() == 2) sim.step();
    std::printf("  with relativity on the stars touched after %.4f s; Peters' formula gives %.4f s\n",
                sim.time() * units::SECONDS_PER_DAY, peters * units::SECONDS_PER_DAY);
    CHECK(sim.getBodyCount() == 1, "%zu bodies left, the stars should have merged", sim.getBodyCount());
    if (sim.getBodyCount() != 1) return;
    const Body& left = sim.getBodies()[0];
    const double km = left.radius * units::KM_PER_AU, expectedKm = (m1 + m2) * 2.9533;
    std::printf("  left: a %.2f Msun '%s' with a %.3f km horizon\n", left.mass, left.description().c_str(), km);
    CHECK(left.isBlackHole(), "the merged stars didn't collapse into a black hole");
    CHECK(relative(left.mass, m1 + m2) < 1e-12, "mass %.6f, expected %.6f", left.mass, m1 + m2);
    CHECK(relative(km, expectedKm) < 1e-3, "the horizon is %.4f km, expected %.4f", km, expectedKm);
    CHECK(sim.time() < peters, "with relativity on the stars took %.4f s, longer than Peters' %.4f s",
          sim.time() * units::SECONDS_PER_DAY, peters * units::SECONDS_PER_DAY);
    CHECK(sim.radiatedEnergy() > 0.0, "no energy was counted as carried away by the waves");
}

void testSkyDirection() {
    // Catalog positions turned into Galactic longitude and latitude. Sirius at right ascension
    // 101.287083 and declination -16.716111 is at l = 227.230, b = -8.890. The Large Magellanic
    // Cloud at 5h 23m 34.5s, -69 45' 22" (Sky & Telescope) is at l = 280.5, b = -32.9 (NED)
    auto toLB = [](const Vector3D& d, double& l, double& b) {
        l = std::fmod(std::atan2(d.y, d.x) / units::DEG + 360.0, 360.0);
        b = std::asin(std::clamp(d.z, -1.0, 1.0)) / units::DEG;
    };
    double l = 0.0, b = 0.0;
    const Vector3D sirius = galaxy::skyDirection(101.287083, -16.716111);
    toLB(sirius, l, b);
    std::printf("  Sirius: l = %.3f, b = %.3f\n", l, b);
    CHECK(std::abs(sirius.magnitude() - 1.0) < 1e-9, "the direction's length is %.12f, not 1", sirius.magnitude());
    CHECK(std::abs(l - 227.230) < 0.01 && std::abs(b + 8.890) < 0.01,
          "Sirius is at l = %.3f, b = %.3f, expected 227.230, -8.890", l, b);

    const Vector3D lmc = galaxy::skyDirection(15.0 * (5.0 + 23.0 / 60.0 + 34.5 / 3600.0),
                                              -(69.0 + 45.0 / 60.0 + 22.0 / 3600.0));
    toLB(lmc, l, b);
    std::printf("  Large Magellanic Cloud: l = %.2f, b = %.2f\n", l, b);
    CHECK(std::abs(l - 280.5) < 0.1 && std::abs(b + 32.9) < 0.1,
          "the Large Magellanic Cloud is at l = %.2f, b = %.2f, expected 280.5, -32.9", l, b);
}

void testSkyElsewhere() {
    // Each scene's place in the Galaxy. Alpha Centauri is 1.3384 pc away (Kervella et al. 2016) at
    // l = 315.8, b = -0.7 (Spektrum's table of the brightest stars). Sgr A* is GRAVITY's 8,277 pc
    // away, at the Galactic center: l and b within 0.2 degrees of 0
    auto toLB = [](const Vector3D& d, double& l, double& b) {
        const Vector3D u = d.normalized();
        l = std::fmod(std::atan2(u.y, u.x) / units::DEG + 360.0, 360.0);
        b = std::asin(std::clamp(u.z, -1.0, 1.0)) / units::DEG;
    };
    double l = 0.0, b = 0.0;
    Simulation sim;
    sim.load(Preset::AlphaCentauri);
    const Vector3D alpha = sim.placePc();
    toLB(alpha, l, b);
    std::printf("  Alpha Centauri: %.4f pc away at l = %.2f, b = %.2f\n", alpha.magnitude(), l, b);
    CHECK(std::abs(alpha.magnitude() - 1.3384) < 1e-9, "Alpha Centauri is %.6f pc away, expected 1.3384",
          alpha.magnitude());
    CHECK(std::abs(l - 315.8) < 0.1 && std::abs(b + 0.7) < 0.1, "Alpha Centauri is at l = %.2f, b = %.2f", l, b);

    // From there the Sun is magnitude 4.83 + 5 log10(0.13384) = 0.46
    const double sun = galaxy::apparentMagnitude(4.83, alpha.magnitude());
    std::printf("  the Sun from Alpha Centauri: magnitude %.3f\n", sun);
    CHECK(std::abs(sun - 0.463) < 0.002, "the Sun from Alpha Centauri is magnitude %.3f, expected 0.463", sun);

    sim.load(Preset::GalacticCenter);
    const Vector3D center = sim.placePc();
    toLB(center, l, b);
    std::printf("  Sgr A*: %.0f pc away at l = %.3f, b = %.3f\n", center.magnitude(), l, b);
    CHECK(std::abs(center.magnitude() - 8277.0) < 1e-6, "Sgr A* is %.1f pc away, expected 8277", center.magnitude());
    CHECK((l < 0.2 || l > 359.8) && std::abs(b) < 0.2, "Sgr A* is at l = %.3f, b = %.3f, expected near 0, 0", l, b);

    sim.load(Preset::SolarSystem);
    CHECK(sim.placePc().magnitude() == 0.0, "the solar system isn't at the Sun");

    // The sky image: all of it within 100 pc, half at 500, none past 900
    const double full = galaxy::skyImageShare(50.0), half = galaxy::skyImageShare(500.0);
    const double none = galaxy::skyImageShare(900.0), far = galaxy::skyImageShare(8277.0);
    std::printf("  sky image: %.3f at 50 pc, %.3f at 500, %.3f at 900, %.3f at 8277\n", full, half, none, far);
    CHECK(full == 1.0 && std::abs(half - 0.5) < 1e-12 && none == 0.0 && far == 0.0,
          "the sky image's share is %.3f, %.3f, %.3f, %.3f at 50, 500, 900, 8277 pc", full, half, none, far);
}

void testNeutronStarTides() {
    // Landry & Poisson (2014): as the compactness goes to 0, Gamma1 and Gamma2 go to 1, Newton's
    // h2 = 1 + 2 k2, and their small-C series start 1 - 3C + 4C^2 and 1 + 2C + (51/14) C^2 (eq. 1.3).
    // A black hole, C = 1/2 with k2 = 0, has h2 = 1/4 (eq. 1.4)
    using namespace neutronstar;
    // At C = 0.005 the series' next terms are under 1e-6
    const double small = 0.005;
    const double g1 = surfaceGamma1(small), g2 = surfaceGamma2(small);
    const double series1 = 1.0 - 3.0 * small + 4.0 * small * small;
    const double series2 = 1.0 + 2.0 * small + 51.0 / 14.0 * small * small;
    std::printf("  at C = 0.005: Gamma1 %.8f (series %.8f), Gamma2 %.8f (series %.8f)\n", g1, series1, g2, series2);
    CHECK(std::abs(g1 - series1) < 1e-5, "Gamma1(0.005) = %.8f, the small-C series gives %.8f", g1, series1);
    CHECK(std::abs(g2 - series2) < 1e-5, "Gamma2(0.005) = %.8f, the small-C series gives %.8f", g2, series2);
    CHECK(std::abs(surfaceGamma1(0.0) - 1.0) < 1e-12 && std::abs(surfaceGamma2(0.0) - 1.0) < 1e-12,
          "at C = 0 Gamma1 is %.9f and Gamma2 %.9f, Newton's limit is 1", surfaceGamma1(0.0), surfaceGamma2(0.0));
    const double hole = surfaceGamma1(0.5);
    std::printf("  a black hole's h2: %.9f (Landry & Poisson: 1/4)\n", hole);
    CHECK(std::abs(hole - 0.25) < 1e-12, "a black hole's h2 is %.9f, expected 0.25", hole);

    // k2 from GW170817's Lambda = 190 at 1.4 Msun and EMMA's 12 km
    const double c14 = compactness(1.4);
    std::printf("  C(1.4 Msun) = %.4f, k2 = %.4f\n", c14, loveK2());
    CHECK(std::abs(c14 - 0.1723) < 5e-4, "C at 1.4 Msun is %.4f, expected 0.1723", c14);
    CHECK(std::abs(loveK2() - 0.0432) < 5e-4, "k2 is %.4f, expected 0.0432", loveK2());

    // GW170817's pair: the stretched surfaces touch where d = R (2 + e1 + e2)
    const double m1 = 1.46, m2 = 1.27;
    const double d = contactDistanceAU(m1, m2);
    const double e1 = tidalStretch(m1, m2, d), e2 = tidalStretch(m2, m1, d);
    const double km = d * units::KM_PER_AU;
    std::printf("  h2 %.3f and %.3f; they touch %.2f km apart, stretched %.1f%% and %.1f%%\n", surfaceLove(m1),
                surfaceLove(m2), km, 100.0 * e1, 100.0 * e2);
    CHECK(relative(d, RADIUS_AU * (2.0 + e1 + e2)) < 1e-9, "the contact distance doesn't solve d = R (2 + e1 + e2)");
    CHECK(km > 24.0 && km < 27.0, "they touch %.2f km apart, expected a little over 24", km);
}

void testQuasarBeaming() {
    // A published Doppler factor: S5 1928+738's jet, Lorentz factor 8.1 at 7 degrees to our line
    // of sight, has delta of about 8 (arXiv 1402.2644)
    const double s5 = quasar::dopplerFactor(8.1, 7.0 * units::DEG);
    std::printf("  S5 1928+738: delta %.2f, published about 8\n", s5);
    CHECK(std::abs(s5 - 8.0) < 0.3, "S5 1928+738's Doppler factor came out %.3f, published about 8", s5);

    // The faster-than-light look is biggest at cos angle = beta, where it's beta gamma = sqrt(gamma^2 - 1)
    const double gamma = quasar::JET_LORENTZ, beta = quasar::speedFromLorentz(gamma);
    const double peak = quasar::apparentSpeed(gamma, std::acos(beta));
    CHECK(relative(peak, std::sqrt(gamma * gamma - 1.0)) < 1e-12, "at cos angle = beta the jet seems to move %.12f c, "
          "expected sqrt(gamma^2 - 1) = %.12f c", peak, std::sqrt(gamma * gamma - 1.0));
    double largest = 0.0;
    for (int i = 1; i < 9000; ++i) largest = std::max(largest, quasar::apparentSpeed(gamma, i * 0.01 * units::DEG));
    CHECK(largest <= peak * (1.0 + 1e-12), "an angle gave %.6f c, more than the peak %.6f c", largest, peak);

    // 3C 273's jet, 12 degrees from our line of sight. Its parts are seen moving several times faster
    // than light; one measured 6.5 c (Savolainen et al., arXiv 0708.0144)
    const double angle = quasar::INCLINATION_DEG * units::DEG;
    const double seen = quasar::apparentSpeed(gamma, angle);
    const double toward = quasar::dopplerFactor(gamma, angle);
    const double away = quasar::dopplerFactor(gamma, units::PI - angle);
    const double ratio = quasar::jetToCounterjet(gamma, angle, quasar::JET_SPECTRAL_INDEX);
    std::printf("  3C 273: beta %.5f, seen moving %.2f c, delta %.3f toward us and %.4f away, jet %.3g times "
                "the counterjet\n", beta, seen, toward, away, ratio);
    CHECK(seen > 5.0 && seen < 15.0, "3C 273's jet seems to move %.2f c, outside the measured range", seen);
    // The ratio is the two Doppler factors' ratio to the power 2 + alpha: two ways to the same number
    const double fromDeltas = std::pow(toward / away, 2.0 + quasar::JET_SPECTRAL_INDEX);
    CHECK(relative(ratio, fromDeltas) < 1e-10, "the jet to counterjet ratio is %.6g, from the Doppler factors %.6g",
          ratio, fromDeltas);
    // The sidebar says about 190,000
    CHECK(ratio > 1.8e5 && ratio < 2.0e5, "the jet outshines the counterjet %.3g times, the sidebar says 190,000",
          ratio);
    // Seen side-on the jet is dimmed, not brightened: delta = 1 / gamma
    CHECK(relative(quasar::dopplerFactor(gamma, 0.5 * units::PI), 1.0 / gamma) < 1e-12,
          "side-on the Doppler factor is %.6f, expected 1 / gamma", quasar::dopplerFactor(gamma, 0.5 * units::PI));
}

void testEddingtonLuminosity() {
    // 4 pi G M m_p c / sigma_T is 1.26e38 erg/s, 1.26e31 W, per solar mass (arXiv 1807.11489, eq. 5.18)
    const double perSun = quasar::eddingtonLuminosityW(1.0);
    std::printf("  per solar mass: %.4e W\n", perSun);
    CHECK(relative(perSun, 1.26e31) < 5e-3, "the Eddington luminosity is %.4e W per solar mass, expected 1.26e31",
          perSun);
    CHECK(relative(quasar::eddingtonLuminosityW(quasar::MASS), quasar::MASS * perSun) < 1e-12,
          "the Eddington luminosity isn't proportional to the mass");

    // 3C 273's light at 5100 angstroms alone is about a quarter of its hole's limit
    const double limit = quasar::eddingtonLuminosityW(quasar::MASS);
    const double share = quasar::L5100_W / limit;
    std::printf("  3C 273: limit %.3e W; its light at 5100 angstroms, %.3e W, is %.1f%% of it, %.2e Suns\n", limit,
                quasar::L5100_W, 100.0 * share, quasar::L5100_W / quasar::SOLAR_LUMINOSITY_W);
    CHECK(share > 0.2 && share < 0.3, "3C 273's light at 5100 angstroms is %.3f of its limit, expected about 0.26",
          share);
}

void testQuasarDrift() {
    // A drift of 1 microarcsecond a year is an acceleration of 4.60566e-11 m/s^2 (Gaia Collaboration, Klioner
    // et al. 2021)
    const double unit = quasar::driftRate(4.60566e-11);
    CHECK(std::abs(unit - 1.0) < 1e-5, "4.60566e-11 m/s^2 drifts %.7f microarcseconds a year, expected 1", unit);

    // EMMA's Sun: 247 km/s round a circle of 8.15 kpc, v^2 / R0 = 2.426e-10 m/s^2, 5.267 a year
    const double a = galaxy::sunAccelerationSI();
    const double rate = quasar::driftRate(a);
    std::printf("  EMMA's Sun accelerates at %.4e m/s^2: quasars drift up to %.3f microarcseconds a year\n", a, rate);
    CHECK(relative(a, 2.42597e-10) < 1e-4, "the Sun accelerates at %.5e m/s^2, expected 2.42597e-10", a);
    CHECK(std::abs(rate - 5.267) < 0.005, "the drift is %.4f microarcseconds a year, expected 5.267", rate);

    // Gaia DR4's acceleration and drift are the same number in two units
    const double dr4 = quasar::driftRate(quasar::DR4_ACCELERATION);
    CHECK(relative(dr4, quasar::DR4_DRIFT) < 0.01, "DR4's acceleration gives %.3f, its drift is %.2f", dr4,
          quasar::DR4_DRIFT);

    // The pattern: nothing straight toward the Galactic center or straight away, the most at 90 degrees
    const Vector3D g(rate, 0.0, 0.0);
    CHECK(quasar::drift(g, Vector3D(1.0, 0.0, 0.0)).magnitude() < 1e-12 &&
              quasar::drift(g, Vector3D(-1.0, 0.0, 0.0)).magnitude() < 1e-12,
          "a source toward the Galactic center or straight away from it drifts");
    CHECK(relative(quasar::drift(g, Vector3D(0.0, 0.0, 1.0)).magnitude(), rate) < 1e-12,
          "the north Galactic pole doesn't drift at the full rate");
    // Everywhere else: across the line of sight, leaning toward the center, rate x sin(angle from the center)
    double worst = 0.0;
    for (int i = 0; i < 200; ++i) {
        const double z = 1.0 - 2.0 * (i + 0.5) / 200.0, phi = 2.399963 * i;
        const double across = std::sqrt(1.0 - z * z);
        const Vector3D u(across * std::cos(phi), across * std::sin(phi), z);
        const Vector3D d = quasar::drift(g, u);
        worst = std::max({worst, std::abs(d.dot(u)) / rate,
                          std::abs(d.magnitude() - rate * std::sqrt(1.0 - u.x * u.x)) / rate});
        CHECK(d.dot(g) >= 0.0, "a source at %.3f, %.3f, %.3f drifts away from the Galactic center", u.x, u.y, u.z);
    }
    CHECK(worst < 1e-12, "the drift is off the pattern by %.2e of the rate", worst);

    // 3C 273, 81.5 degrees from the Galactic center
    const Vector3D q = galaxy::skyDirection(quasar::RA_DEG, quasar::DEC_DEG);
    const double q273 = quasar::drift(g, q).magnitude();
    std::printf("  3C 273, %.2f degrees from the Galactic center, drifts %.3f microarcseconds a year\n",
                std::acos(q.x) / units::DEG, q273);
    CHECK(std::abs(q273 - 5.21) < 0.01, "3C 273 drifts %.4f microarcseconds a year, expected 5.21", q273);

    // Gaia DR4's direction is a few degrees from the Galactic center
    const Vector3D apex = galaxy::skyDirection(quasar::DR4_APEX_RA_DEG, quasar::DR4_APEX_DEC_DEG);
    const double off = std::acos(std::clamp(apex.x, -1.0, 1.0)) / units::DEG;
    std::printf("  Gaia DR4's acceleration points %.2f degrees from the Galactic center\n", off);
    CHECK(off < 6.0, "Gaia DR4's direction is %.2f degrees from the Galactic center", off);

    // EMMA against what Gaia measured. Printed, not checked: they differ, and docs/quasar-drift.md says why
    std::printf("  EMMA %.2f; Gaia EDR3 %.2f +- %.2f (%.1f sigma); Gaia DR4 %.2f +- %.2f (%.1f sigma)\n", rate,
                quasar::EDR3_DRIFT, quasar::EDR3_DRIFT_ERROR, (quasar::EDR3_DRIFT - rate) / quasar::EDR3_DRIFT_ERROR,
                quasar::DR4_DRIFT, quasar::DR4_DRIFT_ERROR, (quasar::DR4_DRIFT - rate) / quasar::DR4_DRIFT_ERROR);
}

void testQuasar3C273() {
    Simulation sim;
    sim.load(Preset::Quasar);
    const std::vector<Body>& bodies = sim.getBodies();
    CHECK(bodies.size() == 1 + QUASAR_CLOUDS, "the scene has %zu bodies, expected the hole and %zu clouds",
          bodies.size(), QUASAR_CLOUDS);
    if (bodies.size() != 1 + QUASAR_CLOUDS) return;
    const Body& hole = bodies[0];
    CHECK(hole.isBlackHole() && hole.name == quasar::NAME && hole.mass == quasar::MASS,
          "the first body isn't 3C 273's hole of 2.6e8 solar masses");

    // Where it is: 550 Mpc away, at Galactic l = 289.95, b = +64.36 (Courvoisier 1998)
    const Vector3D place = sim.placePc();
    const double l = std::fmod(std::atan2(place.y, place.x) / units::DEG + 360.0, 360.0);
    const double b = std::asin(place.z / place.magnitude()) / units::DEG;
    std::printf("  at %.3g pc, l = %.3f, b = %.3f\n", place.magnitude(), l, b);
    CHECK(relative(place.magnitude(), quasar::DISTANCE_PC) < 1e-9, "it's %.6g pc away, expected 5.5e8",
          place.magnitude());
    CHECK(std::abs(l - 289.95) < 0.02 && std::abs(b - 64.36) < 0.02,
          "it's at l = %.3f, b = %.3f, expected 289.95, +64.36", l, b);

    // The jet's axis: 12 degrees from the line of sight toward us, at position angle 222 degrees
    const galaxy::SkyFrame sky = galaxy::skyFrame(quasar::RA_DEG * units::DEG, quasar::DEC_DEG * units::DEG);
    const Vector3D axis = hole.spinAxis;
    const double tilt = std::acos(std::clamp(axis.dot(-sky.away), -1.0, 1.0)) / units::DEG;
    const double pa = std::fmod(std::atan2(axis.dot(sky.east), axis.dot(sky.north)) / units::DEG + 360.0, 360.0);
    CHECK(std::abs(tilt - quasar::INCLINATION_DEG) < 1e-9, "the jet is %.9f degrees from our line of sight, "
          "expected 12", tilt);
    CHECK(std::abs(pa - quasar::JET_PA_DEG) < 1e-9, "the jet's position angle is %.9f degrees, expected 222", pa);
    CHECK(relative(sim.lookDirection(), sky.away) < 1e-12, "the camera doesn't start out looking from Earth");

    // The clouds: circular orbits, tipped at most 45 degrees from the disk, going round the same way,
    // from 0.23 of the mean radius out, and averaging close to GRAVITY's 145 light-days. A circular
    // orbit's speed includes relativity's extra pull, v^2 = GM/r + k RELATIVITY_PULL M^2 / r^2, with k
    // the relativity factor the scene was loaded with
    const double mean = quasar::BLR_RADIUS_LIGHT_DAYS * quasar::AU_PER_LIGHT_DAY;
    const double mu = units::G * quasar::MASS;
    const double pull = sim.relativity() * Gravity::RELATIVITY_PULL * quasar::MASS * quasar::MASS;
    double sum = 0.0, worstCircle = 0.0, steepest = 0.0, innermost = 1e300;
    for (std::size_t i = 1; i < bodies.size(); ++i) {
        const Body& c = bodies[i];
        const double r = c.position.magnitude();
        sum += r;
        innermost = std::min(innermost, r);
        const double circular = mu / r + pull / (r * r);  // the circular speed, squared
        worstCircle = std::max(worstCircle, std::abs(c.velocity.lengthSquared() / circular - 1.0) +
                                                std::abs(c.position.dot(c.velocity)) / (r * c.velocity.magnitude()));
        const Vector3D normal = c.position.cross(c.velocity).normalized();
        steepest = std::max(steepest, std::acos(std::clamp(normal.dot(axis), -1.0, 1.0)) / units::DEG);
        CHECK(c.mass == 0.0 && !c.isNamed(), "a cloud has a mass or a name");
    }
    const double average = sum / static_cast<double>(QUASAR_CLOUDS);
    const double speed = std::sqrt(mu / mean) / units::KMS_TO_AU_PER_DAY;
    std::printf("  clouds: average %.1f light-days, innermost %.1f, steepest orbit %.1f degrees from the disk; "
                "%.0f km/s at the mean radius\n",
                average / quasar::AU_PER_LIGHT_DAY, innermost / quasar::AU_PER_LIGHT_DAY, steepest, speed);
    CHECK(worstCircle < 1e-12, "a cloud's orbit is %.2e off circular", worstCircle);
    CHECK(steepest <= quasar::BLR_HALF_OPENING_DEG + 1e-9, "a cloud orbits %.3f degrees from the disk, more than 45",
          steepest);
    CHECK(innermost >= quasar::BLR_INNER_FRACTION * mean * (1.0 - 1e-12), "a cloud is inside the inner edge");
    CHECK(relative(average, mean) < 0.03, "the clouds average %.1f light-days, expected about 145",
          average / quasar::AU_PER_LIGHT_DAY);
    // The broad lines are this wide because of these speeds: Hbeta's full width at half maximum is
    // 3314 km/s (Zhang et al. 2019). The orbital speed at the mean radius should be close to it
    CHECK(speed > 0.5 * 3314.0 && speed < 2.0 * 3314.0, "at the mean radius clouds move %.0f km/s, far from the "
          "lines' 3314 km/s", speed);

    // Run it 30 years, about the innermost cloud's orbit. Nothing merges, and the clouds keep their
    // distance: the step is short enough
    std::vector<double> before;
    for (const Body& c : bodies) before.push_back(c.position.magnitude());
    const double years = 30.0;
    while (sim.time() < years * units::DAYS_PER_YEAR) sim.step();
    CHECK(sim.getBodies().size() == 1 + QUASAR_CLOUDS, "after 30 years there are %zu bodies", sim.getBodies().size());
    double drift = 0.0;
    for (std::size_t i = 1; i < sim.getBodies().size() && i < before.size(); ++i) {
        const Body& c = sim.getBodies()[i];
        drift = std::max(drift, std::abs((c.position - sim.getBodies()[0].position).magnitude() / before[i] - 1.0));
    }
    std::printf("  after 30 years, the clouds' distances changed by at most %.2e\n", drift);
    CHECK(drift < 1e-4, "after 30 years a cloud's distance changed by %.2e", drift);
}

void testKerrOrbits() {
    // Without spin (shortfall 1): the horizon at 2, the innermost stable orbit at 6, a clock there
    // at sqrt(1 - 3/6) of the far rate, and orbits going round at Kepler's rate, r^(-3/2)
    CHECK(std::abs(kerr::horizon(1.0) - 2.0) < 1e-15, "without spin the horizon is at %.15f", kerr::horizon(1.0));
    CHECK(std::abs(kerr::innermostStableOrbit(1.0) - 6.0) < 1e-12, "without spin the innermost stable orbit is at %.12f",
          kerr::innermostStableOrbit(1.0));
    CHECK(std::abs(kerr::orbitClockRate(6.0, 1.0) - std::sqrt(0.5)) < 1e-14, "at 6 a clock runs at %.15f",
          kerr::orbitClockRate(6.0, 1.0));
    CHECK(relative(kerr::orbitAngularSpeed(6.0, 1.0), std::pow(6.0, -1.5)) < 1e-14, "at 6 the orbit isn't Kepler's");

    // At spin 0.998, the most a hole gets by swallowing a disk, the innermost stable orbit is at
    // 1.237 (Thorne 1974)
    const double thorne = kerr::innermostStableOrbit(0.002);
    std::printf("  innermost stable orbit: 6 without spin, %.4f at 0.998\n", thorne);
    CHECK(std::abs(thorne - 1.237) < 5e-4, "at spin 0.998 the innermost stable orbit is at %.4f, expected 1.237", thorne);

    // At the maximum both meet at 1. Just short of it, the innermost stable orbit is 1 + (4 (1 - a))^(1/3)
    // to first order, which checks the formula keeps its digits at Gargantua's spin
    CHECK(std::abs(kerr::horizon(0.0) - 1.0) < 1e-15 && std::abs(kerr::innermostStableOrbit(0.0) - 1.0) < 1e-12,
          "at the maximum the horizon and the innermost stable orbit aren't both at 1");
    const double d = kerr::SPIN_SHORTFALL;
    const double gap = kerr::innermostStableOrbit(d) - 1.0;
    std::printf("  at 1 - %.0e: horizon 1 + %.3e, innermost stable orbit 1 + %.4e, first order 1 + %.4e\n", d,
                kerr::horizon(d) - 1.0, gap, std::cbrt(4.0 * d));
    CHECK(relative(gap, std::cbrt(4.0 * d)) < 1e-3, "just short of the maximum the innermost stable orbit is 1 + %.4e, "
          "expected about 1 + %.4e", gap, std::cbrt(4.0 * d));

    // GM/c^3 for the Sun is 4.925490947 microseconds (IAU)
    const double sunTime = kerr::timeDays(1.0) * units::SECONDS_PER_DAY;
    CHECK(relative(sunTime, 4.925490947e-6) < 1e-8, "GM/c^3 for the Sun came out %.10e s", sunTime);
}

void testMillersPlanet() {
    // Thorne: one hour on Miller's planet is seven years far away, and it goes round in about 1.7 hours
    const double d = kerr::SPIN_SHORTFALL;
    const double r = kerr::radiusForClockRate(1.0 / kerr::MILLER_SLOWDOWN, d);
    const double isco = kerr::innermostStableOrbit(d);
    const double hours = 2.0 * units::PI / kerr::orbitAngularSpeed(r, d) * kerr::timeDays(kerr::MASS) * 24.0;
    std::printf("  orbit at 1 + %.4e GM/c^2, innermost stable orbit 1 + %.4e; clock %.0f times slow; one orbit %.3f h\n",
                r - 1.0, isco - 1.0, 1.0 / kerr::orbitClockRate(r, d), hours);
    CHECK(relative(kerr::orbitClockRate(r, d), 1.0 / kerr::MILLER_SLOWDOWN) < 1e-9,
          "the orbit's clock runs %.6f times slow, expected 61,362", 1.0 / kerr::orbitClockRate(r, d));
    CHECK(r > isco && r - 1.0 < 2.0 * (isco - 1.0), "the orbit isn't just outside the innermost stable orbit");
    CHECK(std::abs(hours - 1.7) < 0.05, "one orbit takes %.3f h, Thorne gives about 1.7", hours);

    // The scene: Gargantua's horizon inside the orbit, and an hour later the planet is still on it,
    // as far round as its rate says, with nothing swallowed
    Simulation sim;
    sim.load(Preset::Gargantua);
    CHECK(sim.getBodyCount() == 2, "the scene has %zu bodies, expected Gargantua and Miller's planet",
          sim.getBodyCount());
    if (sim.getBodyCount() != 2) return;
    const double unit = kerr::lengthAU(kerr::MASS);
    const Body& hole = find(sim, kerr::NAME);
    CHECK(hole.isBlackHole() && relative(hole.radius, kerr::horizon(d) * unit) < 1e-12,
          "Gargantua's horizon is %.9f AU, expected %.9f", hole.radius, kerr::horizon(d) * unit);
    while (sim.time() < 1.0 / 24.0) sim.step();
    CHECK(sim.getBodyCount() == 2, "after an hour there are %zu bodies", sim.getBodyCount());
    const Body& miller = find(sim, kerr::MILLER);
    const double angle = miller.pinned->phase + miller.pinned->rate * sim.time();
    const Vector3D expected = Vector3D(std::cos(angle), std::sin(angle), 0.0) * (r * unit);
    CHECK(relative(miller.position, expected) < 1e-12, "after an hour Miller's planet is %.2e off its orbit",
          relative(miller.position, expected));
    CHECK(miller.position.magnitude() > hole.radius, "Miller's planet is inside the horizon");
}

// The shadow's edge along a spinning hole's equator, found with the light paths the shader uses. Rays
// leave an eye distance GM/c^2 away in the equator, all pointing the same way, side by side: the hole
// spins round +z, the eye is at -y looking along +y, and side -1 is the side turning toward it. Halving
// the gap between an offset that falls in and one that escapes 40 times finds the edge, which comes back
// as the light's impact parameter b. A ray still going after maxSteps counts as fallen in: the shader
// draws it black. Rays stop inside the photon orbit going round with the spin, as in the shader. Real is
// double for the exact paths and float for the shader's
template <typename Real>
double tracedShadowEdge(double shortfall, double side, double distance, double escape, int maxSteps) {
    using V = kerr::Vec<Real>;
    const Real spin = Real(1.0 - shortfall);
    const Real horizon = kerr::captureRadius(Real(shortfall));
    auto ray = [&](double offset) {
        return kerr::cameraRay(V{Real(side * offset), Real(-distance), Real(0)}, V{Real(0), Real(1), Real(0)}, spin);
    };
    double in = 0.0, out = 12.0;
    for (int i = 0; i < 40; ++i) {
        const double mid = 0.5 * (in + out);
        kerr::Photon<Real> photon = ray(mid);
        if (kerr::traceRay(photon, horizon, Real(escape), maxSteps) == kerr::End::Escaped) out = mid;
        else in = mid;
    }
    return static_cast<double>(kerr::impactParameter(ray(out)));
}

// Page & Thorne's disk brightness from its definition, F = -(1/r) dOmega/dr (E - Omega L)^-2 times the
// integral of (E - Omega L) dL/dr from the innermost stable orbit out to r, worked out numerically.
// 1/r is the square root of the metric's determinant in the equator (Page & Thorne 1974)
double pageThorneFlux(double r, double shortfall) {
    const double a = 1.0 - shortfall, in = kerr::innermostStableOrbit(shortfall);
    auto omega = [&](double x) { return 1.0 / (x * std::sqrt(x) + a); };
    auto energy = [&](double x) { return kerr::orbitEnergy(x, shortfall); };
    auto momentum = [&](double x) { return kerr::orbitAngularMomentum(x, shortfall); };
    auto slope = [](auto f, double x) {
        const double h = 1e-5 * x;
        return (f(x + h) - f(x - h)) / (2.0 * h);
    };
    // Simpson's rule
    const int n = 4000;
    const double step = (r - in) / n;
    double sum = 0.0;
    for (int i = 0; i <= n; ++i) {
        const double x = in + i * step;
        const double weight = (i == 0 || i == n) ? 1.0 : (i % 2 ? 4.0 : 2.0);
        sum += weight * (energy(x) - omega(x) * momentum(x)) * slope(momentum, x);
    }
    const double integral = sum * step / 3.0;
    const double gap = energy(r) - omega(r) * momentum(r);
    return -slope(omega, r) / (gap * gap) * integral / r;
}

void testKerrLight() {
    // Light stays light along a path: H, 0 at the start, stays 0 through up to MAX_STEPS steps past a spin 0.9 hole
    kerr::Photon<double> grazing = kerr::cameraRay(kerr::Vec<double>{-3.0, -56.0, 0.4}, kerr::Vec<double>{0.0, 1.0, 0.0}, 0.9);
    const double startH = kerr::hamiltonian(grazing);
    kerr::traceRay(grazing, kerr::horizon(0.1), 200.0);
    std::printf("  H at the start %.1e, after the ray %.1e\n", startH, kerr::hamiltonian(grazing));
    CHECK(std::abs(startH) < 1e-12, "a ray starts with H = %.2e, not 0", startH);
    // Runge-Kutta's own error, after hundreds of steps close to the hole. The edges below check the paths directly
    CHECK(std::abs(kerr::hamiltonian(grazing)) < 1e-5, "H drifted to %.2e along a ray", kerr::hamiltonian(grazing));

    // Without spin these paths give the old tracer's shadow, sqrt(27) GM/c^2, or 2.598 Rs, on both sides
    CHECK(relative(2.0 * blackhole::SHADOW_RADIUS, std::sqrt(27.0)) < 1e-12, "SHADOW_RADIUS isn't sqrt(27)/2");
    for (const double side : {1.0, -1.0}) {
        const double b = tracedShadowEdge<double>(1.0, side, 56.0, 70.0, 20000);
        std::printf("  no spin, side %+.0f: edge at b = %.5f, sqrt(27) = %.5f\n", side, b, std::sqrt(27.0));
        CHECK(std::abs(std::abs(b) - std::sqrt(27.0)) < 1e-3, "without spin the edge is at %.5f, expected sqrt(27)", b);
    }

    // The edge formula against the general one for spherical photon orbits (Bardeen 1973; Teo 2003),
    // b = -(r^3 - 3r^2 + a^2 r + a^2) / (a (r - 1)), which needs a above 0. At the maximum, 2 and 7
    for (const double d : {0.5, 0.1, 0.002}) {
        const double a = 1.0 - d;
        for (const bool prograde : {true, false}) {
            const double r = kerr::photonOrbit(d, prograde);
            const double general = -(r * r * r - 3.0 * r * r + a * a * r + a * a) / (a * (r - 1.0));
            const double edge = prograde ? kerr::shadowEdge(d, true) : -kerr::shadowEdge(d, false);
            CHECK(relative(edge, general) < 1e-10, "at spin %.3f the %s edge is %.10f, the general formula %.10f", a,
                  prograde ? "prograde" : "retrograde", edge, general);
        }
    }
    CHECK(std::abs(kerr::shadowEdge(0.0, true) - 2.0) < 1e-12 && std::abs(kerr::shadowEdge(0.0, false) - 7.0) < 1e-12,
          "at the maximum the edges are %.12f and %.12f, expected 2 and 7", kerr::shadowEdge(0.0, true),
          kerr::shadowEdge(0.0, false));

    // With spin, the traced edges land on the photon orbits' impact parameters, and the near one is on the
    // side turning toward the eye: the flattened edge. Light going round with the spin, b > 0, gets closer
    for (const double d : {0.5, 0.1, 0.002}) {
        const double toward = tracedShadowEdge<double>(d, -1.0, 56.0, 70.0, 20000);
        const double away = tracedShadowEdge<double>(d, 1.0, 56.0, 70.0, 20000);
        std::printf("  spin %.3f: edges at b = %+.4f and %+.4f, from the photon orbits %+.4f and %+.4f\n", 1.0 - d,
                    toward, away, kerr::shadowEdge(d, true), -kerr::shadowEdge(d, false));
        CHECK(std::abs(toward - kerr::shadowEdge(d, true)) < 2e-3,
              "at spin %.3f the edge turning toward the eye is at b = %.5f, expected %.5f", 1.0 - d, toward,
              kerr::shadowEdge(d, true));
        CHECK(std::abs(away + kerr::shadowEdge(d, false)) < 2e-3,
              "at spin %.3f the edge turning away is at b = %.5f, expected %.5f", 1.0 - d, away,
              -kerr::shadowEdge(d, false));
    }
}

void testKerrDisk() {
    for (const double d : {1.0, 0.5, 0.1, 0.002}) {
        const double a = 1.0 - d, in = kerr::innermostStableOrbit(d);
        // Dark at the inner edge, where the gas stops orbiting and falls in
        CHECK(kerr::diskFlux(in, d) == 0.0 && kerr::diskFlux(0.9 * in, d) == 0.0,
              "at spin %.3f the disk shines at or inside its inner edge", a);
        // Far out, the disk round an ordinary star: 3 / (2 r^3). The logarithms fall off slowly, so far is far
        const double far = 1e12;
        const double newton = kerr::diskFlux(far, d) * far * far * far / 1.5;
        CHECK(std::abs(newton - 1.0) < 1e-3, "at spin %.3f the disk far out is %.5f of Newton's", a, newton);
        // In between, the closed form against Page & Thorne's integral
        for (const double k : {1.2, 2.0, 5.0}) {
            const double r = k * in;
            const double closed = kerr::diskFlux(r, d), integral = pageThorneFlux(r, d);
            CHECK(relative(closed, integral) < 1e-6, "at spin %.3f, r = %.3f, the disk is %.8e, the integral %.8e", a, r,
                  closed, integral);
        }
    }
    // Where a disk without spin is brightest: the closed form's peak
    double peakR = 0.0, peak = 0.0;
    for (double r = 6.0; r < 30.0; r += 1e-3)
        if (kerr::diskFlux(r, 1.0) > peak) {
            peak = kerr::diskFlux(r, 1.0);
            peakR = r;
        }
    std::printf("  without spin the disk is brightest at r = %.2f GM/c^2\n", peakR);

    // The light's shift from the gas, against the tested one for a hole that doesn't spin (black_hole_doppler):
    // light leaving straight ahead or straight behind the gas has b = +-r / sqrt(1 - 2/r)
    for (const double r : {6.0, 10.0, 20.0}) {
        const double v = blackhole::orbitSpeed(0.5 * r);
        for (const double sign : {1.0, -1.0}) {
            const double b = sign * r / std::sqrt(1.0 - 2.0 / r);
            const double spinning = kerr::diskShift(r, b, 1.0);
            const double old = blackhole::frequencyShift(0.5 * r, v, sign, 1e30);
            CHECK(relative(spinning, old) < 1e-12, "at r = %.0f the shift is %.12f, the old tracer's %.12f", r, spinning,
                  old);
        }
        CHECK(relative(kerr::diskShift(r, 0.0, 1.0), kerr::orbitClockRate(r, 1.0)) < 1e-14,
              "light leaving sideways isn't shifted by the clock rate alone");
    }
}

void testKerrSpinCap() {
    // One pixel, as an impact parameter, from the Go to distance: 28 Rs, 56 GM/c^2 (HOLE_VIEW_DISTANCE in
    // main.cpp), with a focal length of about 1050 points (the 45 degree view, 870 points tall)
    constexpr double GO_TO = 56.0, FOCAL = 1050.0, ESCAPE = 80.0;  // the shader's escape: 40 Rs
    const double pixel = GO_TO / FOCAL;
    // For each spin: the exact edge, and where the shader's step budget puts it in doubles and in floats.
    // If doubles and floats agree but both miss, the budget is short, not the precision
    for (const double d : {2e-3, 1e-3, 3e-4, 1e-4, 1e-5}) {
        const double exact = kerr::shadowEdge(d, true);
        const double inDoubles = tracedShadowEdge<double>(d, -1.0, GO_TO, ESCAPE, kerr::MAX_STEPS);
        const double inFloats = tracedShadowEdge<float>(d, -1.0, GO_TO, ESCAPE, kerr::MAX_STEPS);
        std::printf("  spin 1 - %.0e: flattened edge at %.4f, %.2f px from the maximum's; with %d steps, doubles "
                    "%+.2f px, floats %+.2f px\n",
                    d, exact, (exact - 2.0) / pixel, kerr::MAX_STEPS, (inDoubles - exact) / pixel,
                    (inFloats - exact) / pixel);
    }
    const double d = kerr::DRAWN_SHORTFALL;
    // How many steps the drawn spin's flattened edge needs, in floats
    for (const int budget : {600, 1200, 2400, 4800, 9600}) {
        const double edge = tracedShadowEdge<float>(d, -1.0, GO_TO, ESCAPE, budget);
        std::printf("  spin 1 - %.0e, %d steps: floats draw the edge %+.2f px off\n", d, budget,
                    (edge - kerr::shadowEdge(d, true)) / pixel);
    }
    // Spinning closer to 1 moves the flattened edge less than half a pixel
    CHECK((kerr::shadowEdge(d, true) - 2.0) / pixel < 0.5,
          "at the drawn spin the edge is %.2f px from the maximum's", (kerr::shadowEdge(d, true) - 2.0) / pixel);
    // Floats are precise enough: they put the edge where doubles with the same budget do
    const double toward = tracedShadowEdge<float>(d, -1.0, GO_TO, ESCAPE, kerr::MAX_STEPS);
    const double towardDoubles = tracedShadowEdge<double>(d, -1.0, GO_TO, ESCAPE, kerr::MAX_STEPS);
    CHECK(std::abs(toward - towardDoubles) < 0.1 * pixel, "floats draw the flattened edge %.2f px from doubles",
          (toward - towardDoubles) / pixel);
    // What you see: the drawn flattened edge within a pixel of Thorne's, at the maximum, 2. The drawn spin
    // and the step budget each move it a little outward
    std::printf("  drawn: flattened edge at %.4f, %.2f px from Thorne's\n", toward, (toward - 2.0) / pixel);
    CHECK((toward - 2.0) / pixel < 1.0, "the flattened edge is drawn %.2f px from Thorne's", (toward - 2.0) / pixel);
    // The far edge is nowhere near the horizon, and lands within a pixel of the exact one
    const double away = tracedShadowEdge<float>(d, 1.0, GO_TO, ESCAPE, kerr::MAX_STEPS);
    CHECK(std::abs(away + kerr::shadowEdge(d, false)) < pixel,
          "in floats the far edge is drawn at %.4f, %.2f px from %.4f", away,
          (away + kerr::shadowEdge(d, false)) / pixel, -kerr::shadowEdge(d, false));
    // Miller's planet, drawn at that spin, stays outside its horizon and innermost stable orbit
    const double miller = kerr::radiusForClockRate(1.0 / kerr::MILLER_SLOWDOWN, kerr::SPIN_SHORTFALL);
    const double drawnAt = kerr::drawnOrbitRadius(miller, kerr::SPIN_SHORTFALL, d);
    std::printf("  Miller's planet drawn at r = %.4f, the drawn hole's innermost stable orbit %.4f, its clock %.0f "
                "times slow there\n",
                drawnAt, kerr::innermostStableOrbit(d), 1.0 / kerr::orbitClockRate(drawnAt, d));
    CHECK(drawnAt > kerr::innermostStableOrbit(d), "Miller's planet is drawn inside the innermost stable orbit");
}

// The longitude of an orbit's ascending node on the plane square to axis (unit length, along z here):
// the angle of axis x L, the line where the orbit crosses that plane going up
double ascendingNode(const Vector3D& r, const Vector3D& v) {
    const Vector3D l = r.cross(v);
    return std::atan2(l.x, -l.y);
}

void testLenseThirringLageos() {
    // LAGEOS round the spinning Earth: a = 12,270 km, e = 0.0045, i = 110 degrees (Ciufolini 1986, as quoted
    // in arXiv gr-qc/0210065). Earth's GM and its angular momentum per unit mass, 9.8e8 m^2/s, from the IERS
    // Conventions (2010). SI throughout: the formulas take any units that match
    constexpr double GM = 3.986004418e14, J = 9.8e8, C = 299792458.0, A = 12270e3, E = 0.0045;
    constexpr double TILT = 110.0 * units::DEG;
    constexpr double MAS_PER_RAD = 180.0 / units::PI * 3600e3;
    constexpr double SECONDS_PER_YEAR = units::DAYS_PER_YEAR * units::SECONDS_PER_DAY;
    const double node = framedrag::nodeRate(GM, J, A, E, C) * SECONDS_PER_YEAR * MAS_PER_RAD;
    const double pericenter =
        framedrag::pericenterRate(GM, J, A, E, std::cos(TILT), C) * SECONDS_PER_YEAR * MAS_PER_RAD;
    std::printf("  LAGEOS: node %.2f mas/yr (published 31), pericenter %.2f mas/yr (published 31.6)\n", node,
                pericenter);
    CHECK(relative(node, 31.0) < 0.02, "the node turns %.2f mas/yr, published 31", node);
    CHECK(relative(pericenter, 31.6) < 0.02, "the pericenter turns %.2f mas/yr, published 31.6", pericenter);

    // The pull itself gives that node rate: follow LAGEOS for 20 days with Newton's pull and the drag, by
    // fourth-order Runge-Kutta, and compare the node averaged over the first and the last orbit. Earth spins
    // about z; LAGEOS starts at its ascending node, on the x axis, at pericenter
    const Vector3D spin(0.0, 0.0, J);
    auto accel = [&](const Vector3D& r, const Vector3D& v) {
        const double r2 = r.lengthSquared();
        return r * (-GM / (r2 * std::sqrt(r2))) + framedrag::pull(r, v, GM, spin, C);
    };
    const double rp = A * (1.0 - E);
    const double vp = std::sqrt(GM * (1.0 + E) / rp);
    Vector3D r(rp, 0.0, 0.0), v(0.0, vp * std::cos(TILT), vp * std::sin(TILT));
    const double period = 2.0 * units::PI * std::sqrt(A * A * A / GM);
    constexpr int PER_ORBIT = 1000, ORBITS = 128;
    const double h = period / PER_ORBIT;
    double first = 0.0, last = 0.0;
    for (int k = 0; k < ORBITS * PER_ORBIT; ++k) {
        const Vector3D a1 = accel(r, v);
        const Vector3D a2 = accel(r + v * (0.5 * h), v + a1 * (0.5 * h));
        const Vector3D a3 = accel(r + (v + a1 * (0.5 * h)) * (0.5 * h), v + a2 * (0.5 * h));
        const Vector3D a4 = accel(r + (v + a2 * (0.5 * h)) * h, v + a3 * h);
        r += (v + (a1 + a2 + a3) * (h / 6.0)) * h;
        v += (a1 + a2 * 2.0 + a3 * 2.0 + a4) * (h / 6.0);
        if (k < PER_ORBIT) first += ascendingNode(r, v) / PER_ORBIT;
        if (k >= (ORBITS - 1) * PER_ORBIT) last += ascendingNode(r, v) / PER_ORBIT;
    }
    const double followed = (last - first) / ((ORBITS - 1) * period) * SECONDS_PER_YEAR * MAS_PER_RAD;
    std::printf("  followed for %d orbits: the node turns %.2f mas/yr\n", ORBITS, followed);
    CHECK(relative(followed, node) < 0.01, "followed, the node turns %.2f mas/yr, the formula says %.2f", followed,
          node);
}

void testLenseThirringOrbit() {
    // A star round a spinning hole of 4.3 million Suns, through Gravity and Verlet as the app runs them:
    // a = 100 AU, e = 0.5, tilted 60 degrees to the hole's equator. Its node should turn at Lense and
    // Thirring's rate, and an orbit in the equator, or round a hole that doesn't spin, shouldn't tilt
    constexpr double MASS = 4.3e6, SPIN = 0.9, A = 100.0, E = 0.5;
    const double gm = units::G * MASS;
    const double period = 2.0 * units::PI * std::sqrt(A * A * A / gm);
    constexpr int PER_ORBIT = 400, ORBITS = 20;

    // Runs a star started at pericenter on the x axis, tilted by tilt about x, round a hole spinning at
    // spin about z, and returns the node averaged over the first and the last orbit, how far the orbit's
    // axis moved off z at the end, and its farthest distance. Relativity's extra pull makes the orbit a
    // little smaller than Newton's a = 100 AU for the same start, about 1%, and the drag goes as 1/a^3,
    // so the check uses the orbit's own size: from its pericenter, where it starts, and its apocenter
    struct Run {
        double first = 0.0, last = 0.0, offAxis = 0.0, farthest = 0.0;
    };
    auto run = [&](double spin, double tilt) {
        World world;
        world.bodies.push_back(Body::blackHole("hole", "", MASS, spin, Vector3D(0.0, 0.0, 1.0), Vector3D(),
                                               Vector3D()));
        const double rp = A * (1.0 - E);
        const double vp = std::sqrt(gm * (1.0 + E) / rp);
        world.bodies.push_back(Body("star", "", 0.0, 1e-9, Rgb{}, Vector3D(rp, 0.0, 0.0),
                                    Vector3D(0.0, vp * std::cos(tilt), vp * std::sin(tilt))));
        Gravity gravity;
        VerletIntegrator verlet;
        Run out;
        for (int k = 0; k < ORBITS * PER_ORBIT; ++k) {
            verlet.step(world, gravity, period / PER_ORBIT, {});
            const Body& star = world.bodies[1];
            const Vector3D r = star.position - world.bodies[0].position;
            const Vector3D v = star.velocity - world.bodies[0].velocity;
            if (tilt != 0.0) {
                if (k < PER_ORBIT) out.first += ascendingNode(r, v) / PER_ORBIT;
                if (k >= (ORBITS - 1) * PER_ORBIT) out.last += ascendingNode(r, v) / PER_ORBIT;
            }
            const Vector3D l = r.cross(v).normalized();
            out.offAxis = std::sqrt(l.x * l.x + l.y * l.y);
            out.farthest = std::max(out.farthest, r.magnitude());
        }
        return out;
    };

    const Run tilted = run(SPIN, 60.0 * units::DEG);
    const double j = SPIN * gm / units::SPEED_OF_LIGHT;
    const double nearest = A * (1.0 - E);
    const double a = 0.5 * (nearest + tilted.farthest);
    const double e = (tilted.farthest - nearest) / (tilted.farthest + nearest);
    // Per stretch of Newton's period, which is how the laps above were counted
    const double expected = framedrag::nodeRate(gm, j, a, e, units::SPEED_OF_LIGHT) * period;
    const double newtons = framedrag::nodeRate(gm, j, A, E, units::SPEED_OF_LIGHT) * period;
    const double measured = (tilted.last - tilted.first) / (ORBITS - 1);
    std::printf("  orbit: a = %.3f AU, e = %.4f; node: %.4e rad a lap, Lense and Thirring's %.4e (%.4e for Newton's "
                "a and e)\n",
                a, e, measured, expected, newtons);
    CHECK(relative(measured, expected) < 0.01, "the node turns %.4e rad a lap, the formula says %.4e", measured,
          expected);

    const Run still = run(0.0, 60.0 * units::DEG);
    CHECK(std::abs(still.last - still.first) < 1e-10, "without spin the node moved %.3e rad",
          still.last - still.first);

    const Run equator = run(SPIN, 0.0);
    CHECK(equator.offAxis < 1e-12, "an orbit in the hole's equator tilted %.3e rad", equator.offAxis);
}

void testLenseThirringNoWork() {
    // The pull is square to the relative velocity, so it never does work, for any position, velocity and
    // spin direction
    std::mt19937 rng(2026);
    std::uniform_real_distribution<double> u(-1.0, 1.0);
    double worst = 0.0;
    for (int k = 0; k < 1000; ++k) {
        const Vector3D r(u(rng), u(rng), u(rng)), v(u(rng), u(rng), u(rng)), j(u(rng), u(rng), u(rng));
        const Vector3D p = framedrag::pull(r * 100.0, v * 0.1, 1.0, j, units::SPEED_OF_LIGHT);
        if (p.magnitude() > 0.0) worst = std::max(worst, std::abs(p.dot(v)) / (p.magnitude() * v.magnitude()));
    }
    CHECK(worst < 1e-12, "the pull's share along the velocity reaches %.3e", worst);

    // In Gravity the hole feels the opposite pull, so a pair's momentum stays the same: with the
    // relativity terms on, the total of m a is still zero
    std::vector<Body> bodies;
    bodies.push_back(Body::blackHole("hole", "", 1e6, 0.998, Vector3D(0.3, -0.2, 0.9).normalized(), Vector3D(),
                                     Vector3D(0.01, 0.0, 0.0)));
    bodies.push_back(Body("star", "", 3.0, 1e-3, Rgb{}, Vector3D(40.0, 10.0, -5.0), Vector3D(-2.0, 15.0, 4.0)));
    Gravity gravity;
    gravity.relativity = 100.0;
    gravity.accelerate(bodies);
    const Vector3D total = bodies[0].acceleration * bodies[0].mass + bodies[1].acceleration * bodies[1].mass;
    const double scale = (bodies[1].acceleration * bodies[1].mass).magnitude();
    CHECK(total.magnitude() < 1e-12 * scale, "the pair's momentum changes at %.3e of the pull",
          total.magnitude() / scale);
}

// Simpson's rule for f on [a, b] in n pieces (n even)
template <class F>
double simpson(F f, double a, double b, int n) {
    const double h = (b - a) / n;
    double sum = f(a) + f(b);
    for (int i = 1; i < n; ++i) sum += f(a + i * h) * (i % 2 ? 4.0 : 2.0);
    return sum * h / 3.0;
}

// The mass of a density that depends on R and z, over the whole Galaxy: 2 pi R dR dz, both halves of z
template <class F>
double diskMass(F rho, double rMax, double zMax) {
    return simpson([&](double R) {
               return 2.0 * units::PI * R * 2.0 * simpson([&](double z) { return rho(R, z); }, 0.0, zMax, 400);
           },
           0.0, rMax, 800);
}

// The mass of a density that depends on m = sqrt(R^2 + (z/q)^2) only: 4 pi q m^2 dm, stepped in ln m
template <class F>
double spheroidMass(F rho, double q, double mMin, double mMax) {
    return simpson([&](double u) {
               const double m = std::exp(u);
               return 4.0 * units::PI * q * m * m * m * rho(m);
           },
           std::log(mMin), std::log(mMax), 4000);
}

void testGalaxyModelMasses() {
    using namespace galaxymodel;
    // McMillan (2017): his section 2.1 gives the bulge 8.9e9 Msun for a scale density of 9.93e10 Msun/kpc^3,
    // so 8.82e9 for Table 3's 98.4 Msun/pc^3. Table 3 itself lists 9.23e9, which that density doesn't give:
    // a mismatch inside the paper, 4%. All stars (bulge and both disks): Table 3's 5.43e10 Msun
    const double bulge = spheroidMass([](double m) { return bulgeDensity(m, 0.0); }, BULGE_Q, 1e-3, 3e4);
    const double thin = diskMass(thinDiskDensity, 30.0 * THIN_RD, 30.0 * THIN_ZD);
    const double thick = diskMass(thickDiskDensity, 30.0 * THICK_RD, 30.0 * THICK_ZD);
    std::printf("  bulge %.3e, thin disk %.3e (2 pi Sigma0 Rd^2 = %.3e), thick disk %.3e (%.3e), stars %.3e Msun\n",
                bulge, thin, 2.0 * units::PI * THIN_SIGMA0 * THIN_RD * THIN_RD, thick,
                2.0 * units::PI * THICK_SIGMA0 * THICK_RD * THICK_RD, bulge + thin + thick);
    const double bulgeFromText = 8.9e9 * BULGE_RHO0 / 99.3;
    CHECK(relative(bulge, bulgeFromText) < 0.02, "the bulge holds %.3e Msun, McMillan's text gives %.3e", bulge,
          bulgeFromText);
    CHECK(relative(thin, 2.0 * units::PI * THIN_SIGMA0 * THIN_RD * THIN_RD) < 1e-3, "the thin disk holds %.4e", thin);
    CHECK(relative(thick, 2.0 * units::PI * THICK_SIGMA0 * THICK_RD * THICK_RD) < 1e-3, "the thick disk holds %.4e",
          thick);
    CHECK(relative(bulge + thin + thick, 5.43e10) < 0.02, "the stars add up to %.3e Msun, McMillan's 5.43e10",
          bulge + thin + thick);

    // McMillan's Table 1: HI 1.1e10 and H2 1.2e9 Msun, both quoted to two figures. (His text gives the
    // mass as 2 pi Sigma0 Rd Rm K2(2 sqrt(Rm/Rd)), which is half these: the integral has a factor 2 more)
    const double atomic = diskMass(atomicGasDensity, 30.0 * HI_RD, 40.0 * HI_ZD);
    const double molecular = diskMass(molecularGasDensity, 30.0 * H2_RD, 40.0 * H2_ZD);
    std::printf("  gas: HI %.3e, H2 %.3e Msun\n", atomic, molecular);
    CHECK(relative(atomic, 1.1e10) < 0.05, "the HI disk holds %.3e Msun, McMillan's 1.1e10", atomic);
    CHECK(relative(molecular, 1.2e9) < 0.05, "the H2 disk holds %.3e Msun, McMillan's 1.2e9", molecular);

    // The nuclear star cluster holds Schoedel's 2.5e7 Msun
    const double nsc = spheroidMass([](double m) { return nscDensity(m, 0.0); }, NSC_Q, 1e-6, 1e4);
    std::printf("  nuclear star cluster %.4e Msun\n", nsc);
    CHECK(relative(nsc, NSC_MASS) < 0.01, "the nuclear star cluster holds %.4e Msun", nsc);
}

void testGalaxyModelShape() {
    using namespace galaxymodel;
    // A round Prugniel-Simien cluster puts half its mass inside Re seen in projection, as the Sersic
    // profile it stands in for does: the mass inside the sphere of radius Re, plus the parts of the
    // shells beyond it that fall inside the cylinder
    const double rho0 = sersicRho0(1.0, NSC_RE, NSC_N, 1.0);
    auto rho = [&](double r) { return sersicDensity(r, rho0, NSC_RE, NSC_N); };
    const double inSphere = spheroidMass(rho, 1.0, 1e-6 * NSC_RE, NSC_RE);
    const double outside = simpson([&](double u) {
                                       const double r = std::exp(u);
                                       const double share = 1.0 - std::sqrt(1.0 - NSC_RE * NSC_RE / (r * r));
                                       return 4.0 * units::PI * r * r * r * rho(r) * share;
                                   },
                                   std::log(NSC_RE), std::log(1e4 * NSC_RE), 8000);
    std::printf("  inside Re seen in projection: %.4f of the mass\n", inSphere + outside);
    CHECK(std::abs(inSphere + outside - 0.5) < 0.01, "a Sersic n = 2 cluster has %.4f of its mass inside Re",
          inSphere + outside);

    // At the Sun the thick disk is 0.12 of the thin one, the Juric et al. (2008) ratio McMillan fitted to
    const Place sun = placeOf(Vector3D());
    const Stars here = starsAt(sun);
    std::printf("  at the Sun: R = %.0f pc; stars %.4f Msun/pc^3, thick/thin %.3f; gas %.4f Msun/pc^3\n", sun.R,
                here.total(), here.thick / here.thin, gasDensity(sun));
    CHECK(std::abs(sun.R - galaxy::R0_KPC * 1000.0) < 1e-9 && sun.z == 0.0, "the Sun isn't at R0 in the plane");
    CHECK(relative(here.thick / here.thin, 0.12) < 0.1, "thick/thin at the Sun is %.3f", here.thick / here.thin);

    // Dust: the extinction it gives along the plane near the Sun, for a look; the classic figure is
    // about 2 magnitudes per kiloparsec
    const double perKpc = 1000.0 * extinctionPerPc(sun);
    std::printf("  extinction in the plane at the Sun: %.2f mag/kpc\n", perKpc);
    CHECK(perKpc > 1.0 && perKpc < 3.0, "the dust dims %.2f mag/kpc at the Sun", perKpc);

    // The Galactic center is the densest place, and the plane denser than above it
    const Place center = placeOf(Vector3D(galaxy::R0_KPC * 1000.0, 0.0, 0.0));
    CHECK(center.R < 1e-9, "the Galactic center isn't on the axis");
    CHECK(starsAt(Place{1.0, 0.0}).total() > starsAt(Place{100.0, 0.0}).total() &&
              starsAt(Place{100.0, 0.0}).total() > starsAt(sun).total(),
          "the stars don't thin out from the center");
    CHECK(starsAt(Place{sun.R, 0.0}).total() > starsAt(Place{sun.R, 1000.0}).total(), "the plane isn't the densest");
}

void testGalaxySkyLight() {
    using namespace galaxymodel;
    const Vector3D center = defaultCenterPc();
    auto toward = [](double lDeg, double bDeg) {
        const double l = lDeg * units::DEG, b = bDeg * units::DEG;
        return Vector3D(std::cos(b) * std::cos(l), std::cos(b) * std::sin(l), std::sin(b));
    };

    // From the Sun the model is the same either side of the line to the center, l and -l
    double worst = 0.0;
    for (const double l : {10.0, 45.0, 90.0, 135.0})
        for (const double b : {0.0, 5.0, 30.0})
            worst = std::max(worst, relative(skyLight(Vector3D(), toward(-l, b), center).mean(),
                                             skyLight(Vector3D(), toward(l, b), center).mean()));
    CHECK(worst < 1e-9, "from the Sun, l and -l differ by %.3e", worst);

    // The band against the poles, from the Sun
    double band = 0.0, poles = 0.0, brightest = 0.0;
    int inBand = 0, atPoles = 0;
    for (int l = -180; l < 180; l += 10) {
        for (const double b : {-8.0, -4.0, 0.0, 4.0, 8.0}) {
            const double light = skyLight(Vector3D(), toward(l, b), center).mean();
            band += light;
            brightest = std::max(brightest, light);
            ++inBand;
        }
        for (const double b : {-75.0, -60.0, 60.0, 75.0}) {
            poles += skyLight(Vector3D(), toward(l, b), center).mean();
            ++atPoles;
        }
    }
    band /= inBand;
    poles /= atPoles;
    const SkyLight toCenter = skyLight(Vector3D(), toward(0.0, 0.0), center);
    std::printf("  from the Sun: band %.1f, |b| over 60 degrees %.1f Msun/pc^2 of light, %.2f times; dust to the "
                "center A_V = %.1f mag\n",
                band, poles, band / poles, toCenter.extinction);
    CHECK(band > poles, "from the Sun the band (%.1f) isn't brighter than high latitudes (%.1f)", band, poles);
    CHECK(toCenter.extinction > 10.0, "only %.1f magnitudes of dust between the Sun and the center",
          toCenter.extinction);

    // From 50 kpc above the center, the Galaxy below outshines the empty sky above
    const Vector3D above = center + Vector3D(0.0, 0.0, 50000.0);
    const double down = skyLight(above, toward(0.0, -90.0), center).mean();
    const double up = skyLight(above, toward(0.0, 90.0), center).mean();
    std::printf("  from 50 kpc above the center: %.3e looking down, %.3e looking up\n", down, up);
    CHECK(down > 0.0 && up < 1e-3 * down, "from above, down %.3e and up %.3e", down, up);

    // From inside the nuclear star cluster, 0.005 pc (about 1,000 AU) from Sgr A*, the dimmest direction
    // outshines the Sun's brightest by far
    const Vector3D inside = center + Vector3D(0.005, 0.0, 0.0);
    double dimmest = std::numeric_limits<double>::infinity();
    for (int k = 0; k < 64; ++k) {
        const double z = 1.0 - 2.0 * (k + 0.5) / 64.0, across = std::sqrt(1.0 - z * z), phi = 2.399963229728653 * k;
        dimmest = std::min(dimmest, skyLight(inside, Vector3D(across * std::cos(phi), across * std::sin(phi), z), center).mean());
    }
    std::printf("  from 0.005 pc off Sgr A*: dimmest direction %.3e, the Sun's brightest %.3e, %.0f times\n", dimmest,
                brightest, dimmest / brightest);
    CHECK(dimmest > 100.0 * brightest, "near Sgr A* the dimmest direction is only %.1f times the Sun's brightest",
          dimmest / brightest);
}

void testGalaxyFaceMap() {
    using namespace galaxymodel;
    // A 2 x 2 picture lit only in its bottom-left texel: the quarter toward the Sun (below the center) and
    // toward Galactic longitude 90 (left). A point there reads it; the other quarters don't
    FaceMap face;
    face.size = 2;
    face.light.assign(12, 0.f);
    for (int c = 0; c < 3; ++c) face.light[static_cast<std::size_t>((1 * 2 + 0) * 3 + c)] = 1.f;  // row 1, column 0
    normalizeFace(face);
    double at[3];
    faceAt(face, -5000.0, 5000.0, at);
    CHECK(at[0] > 0.0, "toward the Sun and l = 90 the picture is dark");
    for (const auto& [x, y] : {std::pair{5000.0, 5000.0}, std::pair{-5000.0, -5000.0}, std::pair{5000.0, -5000.0}}) {
        faceAt(face, x, y, at);
        CHECK(at[0] == 0.0, "the picture is lit at (%.0f, %.0f) pc", x, y);
    }
    faceAt(face, 0.0, 0.6 * FACE_PC_ACROSS, at);
    CHECK(at[0] == 0.0, "the picture reaches past its edge");

    // Its light adds up to McMillan's stars: one texel a quarter of the picture's area
    const double area = FACE_PC_ACROSS * FACE_PC_ACROSS / 4.0;
    faceAt(face, -5000.0, 5000.0, at);
    CHECK(relative(at[0] * area, FACE_TOTAL) < 1e-12, "the picture adds up to %.4e Msun", at[0] * area);

    // The Sun's spot: R0 straight below the middle, at v = 0.5 + R0 / span, about 0.705
    const double v = 0.5 + galaxy::R0_KPC * 1000.0 / FACE_PC_ACROSS;
    std::printf("  the Sun sits at %.4f of the picture's height\n", v);
    CHECK(std::abs(v - 0.7048) < 0.002, "the Sun sits at %.4f of the picture's height, not 0.7048", v);

    // With a picture of even light, the light seen from the Sun is the same either side of the center
    FaceMap even;
    even.size = 64;
    even.light.assign(64 * 64 * 3, 1.f);
    normalizeFace(even);
    const Vector3D center = defaultCenterPc();
    for (const double l : {30.0, 90.0, 150.0}) {
        const double a = l * units::DEG;
        const double plus = skyLight(Vector3D(), Vector3D(std::cos(a), std::sin(a), 0.0), center, &even).mean();
        const double minus = skyLight(Vector3D(), Vector3D(std::cos(a), -std::sin(a), 0.0), center, &even).mean();
        CHECK(relative(plus, minus) < 1e-6, "an even picture looks different at l = %.0f and -%.0f", l, l);
    }
}

struct Test {
    const char* name;
    void (*run)();
};

const Test TESTS[] = {
    {"calendar", testCalendar},
    {"horizons_parse", testHorizonsParse},
    {"horizons_reply", testHorizonsReply},
    {"j2000_start", testJ2000Start},
    {"earth_year", testEarthYear},
    {"conservation", testConservation},
    {"close_pass", testClosePass},
    {"head_on_merge", testHeadOnMerge},
    {"barnes_hut", testBarnesHut},
    {"dominant_body", testDominantBody},
    {"trail_smoothness", testTrailSmoothness},
    {"clock", testClock},
    {"ias15_earth_year", testIas15EarthYear},
    {"ias15_conservation", testIas15Conservation},
    {"ias15_close_pass", testIas15ClosePass},
    {"ias15_head_on_merge", testIas15HeadOnMerge},
    {"ias15_guard", testIas15Guard},
    {"crowded_close_pass", testCrowdedClosePass},
    {"inclination", testInclination},
    {"galactic_frame", testGalacticFrame},
    {"black_hole_radius", testBlackHoleRadius},
    {"black_hole_shadow", testBlackHoleShadow},
    {"black_hole_photon_sphere", testBlackHolePhotonSphere},
    {"black_hole_bending", testBlackHoleBending},
    {"black_hole_doppler", testBlackHoleDoppler},
    {"body_spin", testBodySpin},
    {"black_hole_horizon", testBlackHoleHorizon},
    {"black_hole_swallow", testBlackHoleSwallow},
    {"neutron_star_body", testNeutronStarBody},
    {"neutron_star_grows", testNeutronStarGrows},
    {"neutron_star_collapse", testNeutronStarCollapse},
    {"neutron_star_apparent_radius", testNeutronStarApparentRadius},
    {"mercury_precession", testMercuryPrecession},
    {"s2_precession", testS2Precession},
    {"pair_softening", testPairSoftening},
    {"circular_pair", testCircularPair},
    {"peters_inspiral", testPetersInspiral},
    {"gw170817_band", testGw170817Band},
    {"neutron_star_field_lines", testNeutronStarFieldLines},
    {"neutron_star_merger", testNeutronStarMerger},
    {"sky_direction", testSkyDirection},
    {"neutron_star_tides", testNeutronStarTides},
    {"sky_elsewhere", testSkyElsewhere},
    {"quasar_beaming", testQuasarBeaming},
    {"eddington_luminosity", testEddingtonLuminosity},
    {"quasar_3c273", testQuasar3C273},
    {"quasar_drift", testQuasarDrift},
    {"kerr_orbits", testKerrOrbits},
    {"millers_planet", testMillersPlanet},
    {"kerr_light", testKerrLight},
    {"kerr_disk", testKerrDisk},
    {"kerr_spin_cap", testKerrSpinCap},
    {"lense_thirring_lageos", testLenseThirringLageos},
    {"lense_thirring_orbit", testLenseThirringOrbit},
    {"lense_thirring_no_work", testLenseThirringNoWork},
    {"galaxy_model_masses", testGalaxyModelMasses},
    {"galaxy_model_shape", testGalaxyModelShape},
    {"galaxy_sky_light", testGalaxySkyLight},
    {"galaxy_face_map", testGalaxyFaceMap},
};

}

int main(int argc, char** argv) {
    const char* only = argc > 1 ? argv[1] : nullptr;
    bool ran = false;
    for (const Test& t : TESTS) {
        if (only && std::strcmp(only, t.name) != 0) continue;
        std::printf("%s\n", t.name);
        t.run();
        ran = true;
    }
    if (!ran) {
        std::printf("no test named %s\n", only);
        return 1;
    }
    if (failures) std::printf("%d check(s) failed\n", failures);
    else std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
