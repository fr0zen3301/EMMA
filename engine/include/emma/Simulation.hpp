#ifndef SIMULATION_HPP
#define SIMULATION_HPP

#include "emma/Body.hpp"
#include "emma/Collisions.hpp"
#include "emma/Constants.hpp"
#include "emma/Gravity.hpp"
#include "emma/Integrator.hpp"
#include "emma/Presets.hpp"
#include "emma/VerletIntegrator.hpp"
#include "emma/World.hpp"
#include <cstddef>
#include <memory>
#include <vector>

namespace emma {

// A running system: its bodies, the gravity and integrator that move them, and collisions.
// The app talks to the engine through this class
class Simulation {
public:
    static constexpr float FLASH_LIFETIME = 0.5f;  // seconds of real time
    static constexpr double MIN_STEP = 1e-12;      // days (86 ns), the shortest step allowed

    // Settings from the parts, under the names the app and tests use
    static constexpr double SOFTENING = Gravity::SOFTENING;
    static constexpr double THETA = Gravity::THETA;
    static constexpr std::size_t DIRECT_LIMIT = Gravity::DIRECT_LIMIT;
    static constexpr double ETA = VerletIntegrator::ETA;
    static constexpr int MAX_SUBSTEPS = VerletIntegrator::MAX_SUBSTEPS;
    static constexpr std::size_t MAX_TRAIL = World::MAX_TRAIL;
    static constexpr double TRAIL_TURN = World::TRAIL_TURN;

    // Loads a preset. The solar system uses the snapshot if there is one
    void load(Preset preset, const SolarSnapshot* snapshot = nullptr);
    void clear();

    void step();                       // one fixed step of timeStep() days
    // Makes the step shorter for slow speeds and real time (never longer than the preset's)
    void limitStep(double maxDays);
    void updateEffects(float realDt);  // merge flashes

    void addBody(double mass, const Vector3D& position, const Vector3D& velocity);
    // Any body, such as a black hole from Body::blackHole
    void addBody(const Body& body);

    // 0 = Newton only, 1 = real relativity, more = exaggerated
    void setRelativity(double factor);
    double relativity() const { return gravity.relativity; }
    // 0 = no gravitational waves, 1 = real, more = exaggerated
    void setRadiation(double factor);
    double radiation() const { return gravity.radiation; }

    // Swaps the integrator. Above DIRECT_LIMIT bodies, IAS15 gives way to Verlet
    void setIntegrator(std::unique_ptr<Integrator> next);
    const Integrator& getIntegrator() const { return *integrator; }

    // The body whose gravity rules at p, or -1 if there are no bodies
    int dominantBody(const Vector3D& p, int exclude = -1) const;
    // Velocity for a circular orbit around the body that rules at p
    Vector3D circularVelocity(const Vector3D& p) const;
    // The path a new body starting at p with velocity v would follow, each point with its time in
    // days since time 0, like a trail's, so the galaxy view can draw it where the Sun had carried it
    std::vector<TrailPoint> predictPath(const Vector3D& p, const Vector3D& v) const;

    double totalEnergy() const;      // Msun AU^2 / day^2
    // The energy gravitational waves have carried away since the preset was loaded, Msun AU^2 / day^2.
    // Added to totalEnergy(), it stays the same as the orbits shrink
    double radiatedEnergy() const { return radiated; }
    Vector3D angularMomentum() const;  // Msun AU^2 / day, about the origin

    const World& getWorld() const { return world; }
    const std::vector<Body>& getBodies() const { return world.bodies; }
    std::size_t getBodyCount() const { return world.bodies.size(); }
    double time() const { return world.time; }        // days since the preset's start
    double timeStep() const { return dt; }            // days
    int lastSubstepCount() const { return lastSubsteps; }  // pieces the last step was split into
    bool hasCalendar() const { return world.hasCalendar; }  // true when time 0 is a real date
    double epoch() const { return world.epoch; }      // Julian day at time 0
    double viewRadius() const { return viewRadiusAU; }
    // The direction the preset is best seen along; zero for any
    const Vector3D& lookDirection() const { return lookAlong; }
    double suggestedTimeScale() const { return timeScaleHint; }
    // Where the scene is in the Galaxy: its origin's position from the Sun, Galactic, parsecs
    const Vector3D& placePc() const { return place; }
    Preset preset() const { return currentPreset; }
    unsigned long long changeCount() const { return world.changes; }  // bumps on add, merge, load, clear

    std::vector<MergeFlash> flashes;

private:
    int strongestPull(const Vector3D& p, int exclude) const;
    void checkIntegrator();  // switches IAS15 to Verlet above DIRECT_LIMIT bodies
    void countWaves();       // adds the energy the waves carried away during the last piece
    void restartWaves();     // counts on from the bodies as they are now

    World world;
    Gravity gravity;
    std::unique_ptr<Integrator> integrator = std::make_unique<VerletIntegrator>();
    Preset currentPreset = Preset::SolarSystem;
    double dt = 0.1;
    double baseDt = 0.1;  // the preset's step, before limitStep()
    double viewRadiusAU = 2.0;
    Vector3D lookAlong;
    double timeScaleHint = 30.0;
    Vector3D place;  // see placePc()
    int lastSubsteps = 1;
    double radiated = 0.0;       // Msun AU^2 / day^2, see radiatedEnergy()
    double powerBefore = 0.0;    // the waves' power at the end of the last piece
    double powerTime = 0.0;      // days, when that was
    double earlierPower = 0.0;   // and at the end of the piece before it
    double earlierTime = 0.0;
    bool hasEarlier = false;     // false right after a restart, when there's no piece before
};

} // namespace emma

#endif
