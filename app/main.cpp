#include "Camera.hpp"
#include "Renderer.hpp"
#include "SceneFrame.hpp"
#include "Ui.hpp"
#include "emma/BlackHole.hpp"
#include "emma/Calendar.hpp"
#include "emma/Clock.hpp"
#include "emma/Constants.hpp"
#include "emma/Galaxy.hpp"
#include "emma/GalaxyModel.hpp"
#include "emma/Horizons.hpp"
#include "emma/Kerr.hpp"
#include "emma/Quasar.hpp"
#include "emma/Simulation.hpp"
#include "imgui.h"
#include "imgui-SFML.h"
#include "emma/IAS15Integrator.hpp"
#include "emma/VerletIntegrator.hpp"
#include <memory>
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <future>
#include <optional>
#include <string>
#include <vector>

using namespace emma;

namespace {
constexpr float SIDEBAR_WIDTH = 290.f;
constexpr float STATUS_HEIGHT = 30.f;
constexpr float ENERGY_REFRESH = 0.25f;     // seconds between energy checks (they're slow)
constexpr std::size_t DRIFT_HISTORY = 120;  // 30 seconds of samples
constexpr double KMS_PER_PIXEL = 0.25;      // 4 px of drag = 1 km/s
constexpr double MAX_LAUNCH_KMS = 200.0;
constexpr float CLICK_SLOP = 4.f;           // px the mouse can move and still count as a click
constexpr double ORBIT_RATE = 0.005;        // radians the view turns per px of right-drag
const sf::Color ARROW_COLOR(217, 207, 255);
const sf::Color ECLIPTIC_COLOR(217, 207, 255, 70);  // the plane clicks land on in the galaxy view, at its brightest
constexpr double HOLE_VIEW_DISTANCE = 28.0;  // Rs: how far "Go to" puts the camera from a hole
// Rs: the closest the camera gets to a hole. From D Rs away its shadow looks 2.598 sqrt(1 - 1/D) / D
// wide (the sine of its angular radius), which reaches the 45 degree view's top and bottom at
// D = 6.22. 6.5 leaves a little space round it, like FOLLOW_MIN_RADII for a body. Closer, the
// shadow fills the whole view and it looks like falling in
constexpr double HOLE_MIN_DISTANCE = 6.5;
constexpr double HOLE_VIEW_TILT = 7.0;       // degrees above the disk that "Go to" looks from
// Rs: how far "Go to" puts the camera from 3C 273, looking from Earth's direction. From 20 Rs the
// shadow is about 15 degrees across, a third of the view, with the disk filling the frame round it.
// The jet's near part passes beside the camera and the rest is behind it
constexpr double QUASAR_VIEW_DISTANCE = 20.0;
// How far 3C 273's jet is drawn as a beam when the hole isn't ray traced, in parsecs. A drawing choice: from
// the scene's starting view, 0.5 pc stays in front of the eye. The real jet runs on for more than 100 kpc
constexpr double JET_BEAM_PC = 0.5;
// The names on the sky sit where things are seen from the Sun. They show only while the camera is
// within this many parsecs of it, about 2,000 AU: there Alpha Centauri, the nearest named star at
// 1.34 pc, has moved under half a degree on the sky
constexpr double SKY_NAMES_REACH_PC = 0.01;
// The galaxy view draws the Sun's whole orbit round Sgr A* once the camera is farther out than this share
// of the orbit's radius (about 400 pc); closer in, the straight arrow the way the Sun is heading
constexpr double SUN_ORBIT_FROM = 0.05;
constexpr int SUN_ORBIT_PIECES = 180;     // straight pieces the circle is drawn in
constexpr double SUN_ARROW_RADIANS = 0.12;  // the arrow on the orbit, from the Sun this far round it
// In the galaxy view the grid fades out as the camera pulls back from these shares of the Sun's orbital
// radius to these, so it doesn't lie over the Milky Way: fully drawn at about 400 pc, gone by 1.6 kpc
constexpr double GRID_FADE_FROM = 0.05;
constexpr double GRID_FADE_TO = 0.2;
constexpr float DOUBLE_CLICK_SECONDS = 0.4f; // longest gap between the two clicks of a double-click
constexpr float GLIDE_SECONDS = 0.4f;        // how long the camera takes to glide to a body
// The closest the camera gets to a body, in its radii. From 1 / sin(22.5 degrees) = 2.61 radii the
// whole body spans the 45 degree view top to bottom; 2.7 leaves a little space round it. Closer,
// it would overfill the view like a wall, which looks the same at every size
constexpr double FOLLOW_MIN_RADII = 2.7;
constexpr std::size_t SHEET_MASSES = 32;     // how many of the heaviest bodies bend the grid
constexpr double NEUTRON_VIEW_RADII = 10.0;  // how far "Go to" puts the camera from a neutron star
// Turns a second a drawn neutron star makes, on the wall clock. Real ones turn up to 716 times a
// second, far too fast for 60 frames a second, and at 0.5 the grid lines move 3 degrees a frame
constexpr double NEUTRON_DRAWN_TURNS = 0.5;
} // namespace

int main(int argc, char** argv) {
    // Smooth the edges of planets and trails
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;
    sf::RenderWindow window(sf::VideoMode({1440u, 900u}), "EMMA (Engine for Multi-body Mechanics and Astrophysics)",
                            sf::Style::Default, sf::State::Windowed, settings);
    window.setFramerateLimit(60);
#ifdef __APPLE__
    // Started from Terminal, macOS can leave the window behind Terminal without focus
    window.requestFocus();
#endif
    if (!ImGui::SFML::Init(window)) return -1;
    // ImGui-SFML ignores the mouse and keyboard while it thinks the window is out of focus, and it
    // checks only here, at Init. On macOS the window often gets focus a moment later without
    // ImGui-SFML hearing of it, so the sidebar ignored clicks until the app was restarted
    bool imguiHasFocus = window.hasFocus();
    ImGui::GetIO().IniFilename = nullptr;  // don't save the window layout

    const std::filesystem::path exeDir =
        argc > 0 ? std::filesystem::path(argv[0]).parent_path() : std::filesystem::path();
    ui::loadFont(exeDir);
    ui::applyTheme();

    Simulation sim;
    Renderer renderer;
    renderer.setAssetFolder(exeDir);
    Camera camera;
    SceneFrame frame;
    bool wasGalactic = false;
    UiState state;
    emma::Clock clock;

    auto layout = [&](sf::Vector2u size) {
        const float w = static_cast<float>(size.x), h = static_cast<float>(size.y);
        window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {w, h})));
        camera.viewport = sf::FloatRect({SIDEBAR_WIDTH, 0.f},
                                        {std::max(1.f, w - SIDEBAR_WIDTH), std::max(1.f, h - STATUS_HEIGHT)});
    };
    // Starting positions: download today's, or use the last saved ones, or average orbits
    const double today = calendar::startOfDay(calendar::julianDayNow());
    const std::filesystem::path cachePath = horizons::defaultCachePath();
    std::optional<SolarSnapshot> solarStart = horizons::loadCache(cachePath);
    std::atomic<int> fetchProgress{0};
    std::atomic<bool> fetchCancel{false};
    // Must come after the atomics above, so it's destroyed first
    std::future<horizons::Result> fetch;
    bool pausedForFetch = false;
    unsigned long long changesAtFetch = 0;
    std::string sourceNote;
    bool canRetry = false;

    bool presetTurnedView = false;  // the last preset turned the camera, so turn it back next time
    auto loadPreset = [&](Preset preset) {
        const Preset before = sim.preset();
        sim.load(preset, preset == Preset::SolarSystem && solarStart ? &*solarStart : nullptr);
        camera.fit(sim.viewRadius());
        const Vector3D look = sim.lookDirection();
        if (look.lengthSquared() > 0.0) {
            // Point the camera along the preset's direction
            const Vector3D d = look.normalized();
            camera.setAngles(std::atan2(-d.x, d.y), -std::asin(std::clamp(d.z, -1.0, 1.0)));
            presetTurnedView = true;
        } else if (presetTurnedView) {
            camera.topView();
            presetTurnedView = false;
        }
        clock.reset();
        clock.timeScale = sim.suggestedTimeScale();
        clock.live = preset == Preset::SolarSystem;  // the solar system starts in real time
        // The merger scene shows the field lines, like the pictures people know
        if (preset == Preset::NeutronStarMerger) state.fieldLines = true;
        // A quasar shines because of its bright disk, so the quasar scene starts with the thin disk and
        // the jet. Gargantua has a thin disk too. Leaving either goes back to the real gas, Sgr A*'s look
        const bool diskScene = preset == Preset::Quasar || preset == Preset::Gargantua;
        if (diskScene) {
            state.holeLook = 1;
            if (preset == Preset::Quasar) state.jet = true;
        } else if (before == Preset::Quasar || before == Preset::Gargantua) {
            state.holeLook = 0;
        }
    };
    auto describeStart = [&]() -> std::string {
        if (!solarStart) return "Mean orbits for 1 January 2000.";
        return "Positions for " + calendar::date(solarStart->julianDay) + " from JPL Horizons.";
    };
    auto startFetch = [&]() {
        fetchProgress = 0;
        fetchCancel = false;
        fetch = std::async(std::launch::async, horizons::fetchSolarSystem, today, &fetchProgress, &fetchCancel);
        canRetry = false;
        changesAtFetch = sim.changeCount();
        if (sim.preset() == Preset::SolarSystem && !clock.paused) {
            clock.paused = true;  // wait for today's positions
            pausedForFetch = true;
        }
    };

    layout(window.getSize());
    loadPreset(Preset::SolarSystem);
    if (solarStart && solarStart->julianDay == today)
        sourceNote = describeStart();  // already downloaded today
    else
        startFetch();

    // Input state
    bool pressing = false, dragging = false, panning = false, orbiting = false;
    sf::Vector2f pressAt, mouse, lastDrag;
    float zoomVelocity = 0.f;
    bool pressOnBody = false;          // the click started on a body
    bool clickedBody = false;          // the last click was on a body too (for double-clicks)
    sf::Clock sinceClick;
    sf::Vector2f lastClickAt;
    std::optional<Vector3D> glideFrom;  // where the camera started gliding from
    float glideTime = 0.f;
    std::vector<Renderer::BlackHoleShot> lastHoles;  // where black holes were drawn last frame, for clicks
    int hiddenBody = -1;  // a body drawn inside a traced hole's picture last frame, Miller's planet: no marker or label
    int neutronStarsAdded = 0;          // for naming the neutron stars you add

    // Timing and diagnostics
    sf::Clock frameClock;
    float behindTimer = 0.f;
    double realTimeAhead = 0.0;  // days the simulation is ahead of the clock, from last frame
    float energyTimer = ENERGY_REFRESH;  // check on the first frame
    unsigned long long baselineChange = ~0ull;
    double clockSlowdown = -1.0;  // for the sidebar's clock readout
    bool clockInBody = false;     // the readout's clock is inside a body
    double neutronTurns = 0.0;    // how far the drawn neutron stars have turned, in turns
    double baseEnergy = 0.0, energyDrift = 0.0, momentumDrift = 0.0;
    double baseRadiated = 0.0, wavesCarried = 0.0;  // energy carried off by gravitational waves
    Vector3D baseMomentum;
    std::vector<float> driftHistory;

    auto inViewport = [&](sf::Vector2f p) {
        return camera.viewport.contains(p) && !ImGui::GetIO().WantCaptureMouse;
    };
    // Where a click lands, in the simulation's coordinates. Normally that's the grid. In the galaxy
    // view the grid is the Galactic plane, so clicks land on the ecliptic through the point the
    // camera looks at instead, and new bodies orbit in the planets' plane
    auto pickSimulation = [&](sf::Vector2f p) -> std::optional<Vector3D> {
        if (!frame.galactic) return camera.pick(p);
        const std::optional<Vector3D> q = camera.pick(p, camera.target, frame.direction(Vector3D(0.0, 0.0, 1.0)));
        if (!q) return std::nullopt;
        return frame.unplace(*q);
    };
    // Turns a mouse drag into a launch speed and direction
    auto dragLaunch = [&](sf::Vector2f to, double& speedKms, double& angle) {
        const sf::Vector2f d = to - pressAt;
        speedKms = std::min(MAX_LAUNCH_KMS, std::hypot(static_cast<double>(d.x), static_cast<double>(d.y)) * KMS_PER_PIXEL);
        const std::optional<Vector3D> from = pickSimulation(pressAt), toward = pickSimulation(to);
        if (from && toward && (toward->x != from->x || toward->y != from->y)) {
            angle = std::atan2(toward->y - from->y, toward->x - from->x);
        } else if (frame.galactic) {
            // The drag's direction on screen, turned back into the simulation's frame
            const Vector3D along = frame.undirection(camera.rightAxis() * static_cast<double>(d.x) -
                                                     camera.upAxis() * static_cast<double>(d.y));
            angle = std::atan2(along.y, along.x);
        } else {
            angle = std::atan2(-static_cast<double>(d.y), static_cast<double>(d.x)) + camera.yaw();  // screen y points down
        }
    };
    // The new body's velocity. It's relative to whatever it's near, so a launch near Earth
    // moves along with Earth
    auto launchVelocity = [&](const Vector3D& at, double speedKms, double angle) -> Vector3D {
        if (state.autoOrbit) return sim.circularVelocity(at);
        const int host = sim.dominantBody(at);
        const Vector3D base = host >= 0 ? sim.getBodies()[static_cast<std::size_t>(host)].velocity : Vector3D();
        return base + Vector3D(std::cos(angle), std::sin(angle)) * (speedKms * units::KMS_TO_AU_PER_DAY);
    };
    // The name of whatever is under a pixel, or empty
    auto nameUnder = [&](sf::Vector2f p) -> std::string {
        const std::vector<Body>& bodies = sim.getBodies();
        const int i = ui::bodyAt(bodies, camera, frame, p, hiddenBody);
        if (i >= 0) return bodies[static_cast<std::size_t>(i)].name;
        for (const Renderer::BlackHoleShot& hole : lastHoles)
            if (ui::overBlackHole(hole, p)) return hole.hole.name;
        return {};
    };
    // A line for a black hole's tooltip saying where it is
    auto holeWhere = [&](const Renderer::BlackHoleShot& shot) -> std::string {
        const std::vector<Body>& bodies = sim.getBodies();
        char line[400];
        if (shot.orbiterDrawn && shot.hole.orbiter) {
            // Its marker and tooltip are hidden, so the hole's tooltip says where it went, and its clock
            const std::size_t o = static_cast<std::size_t>(shot.hole.orbiter->body);
            if (o < bodies.size() && bodies[o].pinned) {
                const Body& orbiter = bodies[o];
                std::snprintf(line, sizeof(line),
                              "%s is in the picture, 3 px in radius, as far outside the\ninnermost stable orbit, for its "
                              "share of the gap\nto the horizon, as it is round the real hole.\n"
                              "Its clock: 1 hour there is %s far away",
                              orbiter.name.c_str(),
                              ui::formatDuration(1.0 / 24.0 / orbiter.pinned->clockRate).c_str());
                return line;
            }
        }
        if (sim.preset() == Preset::Quasar && shot.hole.name == quasar::NAME) {
            // How far, and how bright for its mass
            const double suns = quasar::L5100_W / quasar::SOLAR_LUMINOSITY_W;
            const double share = quasar::L5100_W / quasar::eddingtonLuminosityW(quasar::MASS);
            // How fast it drifts on our sky, as the Sun is pulled toward the Galactic center (Galactic +x)
            const double rate = quasar::driftRate(galaxy::sunAccelerationSI());
            const double drifting =
                quasar::drift(Vector3D(rate, 0.0, 0.0), galaxy::skyDirection(quasar::RA_DEG, quasar::DEC_DEG)).magnitude();
            std::snprintf(line, sizeof(line),
                          "Distance: %.0f Mpc, redshift %.3f\nIts light at 5100 angstroms alone: %.1f trillion Suns,\n"
                          "%.0f%% of its Eddington limit\nSeen from the Sun it drifts %.1f microarcseconds a year\n"
                          "toward Sagittarius, from the Sun's orbit round the Galaxy",
                          quasar::DISTANCE_PC / 1e6, quasar::REDSHIFT, suns / 1e12, 100.0 * share, drifting);
            return line;
        }
        if (shot.hole.body < 0) {
            double sunDistance = galaxy::R0_AU;
            for (const Body& b : bodies)
                if (b.name == "Sun") sunDistance = (frame.place(b.position) - shot.hole.center).magnitude();
            std::snprintf(line, sizeof(line), "Distance: %s from the Sun", ui::formatDistance(sunDistance).c_str());
            return line;
        }
        const std::size_t index = static_cast<std::size_t>(shot.hole.body);
        if (index >= bodies.size()) return {};
        const Body& hole = bodies[index];
        const int hostIndex = sim.dominantBody(hole.position, shot.hole.body);
        if (hostIndex < 0 || bodies[static_cast<std::size_t>(hostIndex)].mass <= hole.mass) return {};
        const Body& host = bodies[static_cast<std::size_t>(hostIndex)];
        const std::string hostName = host.isNamed() ? host.name : host.description();
        std::snprintf(line, sizeof(line), "Distance: %s from %s\nSpeed: %.2f km/s relative to %s",
                      ui::formatDistance((hole.position - host.position).magnitude()).c_str(), hostName.c_str(),
                      (hole.velocity - host.velocity).magnitude() / units::KMS_TO_AU_PER_DAY, hostName.c_str());
        return line;
    };
    // Starts following something, gliding there smoothly
    auto startFollowing = [&](const std::string& name) {
        if (name.empty() || state.follow == name) return;
        state.follow = name;
        glideFrom = camera.target;
        glideTime = 0.f;
    };
    // Points the camera at a followed body (partway, while still gliding)
    auto aimAt = [&](const Vector3D& p, float dt) {
        if (!glideFrom) {
            camera.target = p;
            return;
        }
        glideTime += dt;
        const double k = std::min(1.0, static_cast<double>(glideTime / GLIDE_SECONDS));
        camera.target = *glideFrom + (p - *glideFrom) * (k * k * (3.0 - 2.0 * k));
        if (k >= 1.0) glideFrom.reset();
    };

    while (window.isOpen()) {
        // Tell ImGui-SFML when the window has focus and it hasn't heard
        if (!imguiHasFocus && window.hasFocus()) {
            ImGui::SFML::ProcessEvent(window, sf::Event::FocusGained{});
            imguiHasFocus = true;
        }

        // ------------------------------------------------------------------ events
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            ImGui::SFML::ProcessEvent(window, *event);
            if (event->is<sf::Event::FocusGained>()) imguiHasFocus = true;
            if (event->is<sf::Event::FocusLost>()) imguiHasFocus = false;

            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                layout(resized->size);
            } else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                if (wheel->wheel == sf::Mouse::Wheel::Vertical && inViewport(sf::Vector2f(wheel->position))) {
                    // Scrolling in over a body starts following it
                    if (wheel->delta > 0.f) startFollowing(nameUnder(sf::Vector2f(wheel->position)));
                    zoomVelocity += wheel->delta;
                }
            } else if (const auto* press = event->getIf<sf::Event::MouseButtonPressed>()) {
                const sf::Vector2f at(press->position);
                if (!inViewport(at)) continue;
                if (press->button == sf::Mouse::Button::Left) {
                    pressing = true;
                    dragging = false;
                    pressAt = at;
                    pressOnBody = !nameUnder(at).empty();
                } else if (press->button == sf::Mouse::Button::Right ||
                           press->button == sf::Mouse::Button::Middle) {
                    const bool shift = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
                    if (press->button == sf::Mouse::Button::Middle || shift) panning = true;
                    else orbiting = true;
                    lastDrag = at;
                }
            } else if (const auto* release = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (release->button == sf::Mouse::Button::Left) {
                    if (pressing && pressOnBody && !dragging) {
                        // Clicking a body doesn't add a new one. Double-clicking follows it
                        const sf::Vector2f at(release->position);
                        const sf::Vector2f d = at - lastClickAt;
                        const bool twice = clickedBody &&
                                           sinceClick.getElapsedTime().asSeconds() < DOUBLE_CLICK_SECONDS &&
                                           d.x * d.x + d.y * d.y < 4.f * CLICK_SLOP * CLICK_SLOP;
                        if (twice) {
                            startFollowing(nameUnder(at));
                            clickedBody = false;
                        } else {
                            clickedBody = true;
                            lastClickAt = at;
                            sinceClick.restart();
                        }
                    } else if (pressing) {
                        if (const std::optional<Vector3D> at = pickSimulation(pressAt)) {
                            double speed = state.speedKms, angle = state.angle;
                            if (dragging) dragLaunch(sf::Vector2f(release->position), speed, angle);
                            const Vector3D velocity = launchVelocity(*at, speed, angle);
                            Body body = ui::spawnBody(state, *at, velocity);
                            // A neutron star gets a name, so it can be followed and gone to
                            if (body.isNeutronStar())
                                body.name = "Neutron star " + std::to_string(++neutronStarsAdded);
                            sim.addBody(body);
                        }
                        clickedBody = false;
                    }
                    pressing = false;
                    dragging = false;
                } else {
                    panning = false;
                    orbiting = false;
                }
            } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
                const sf::Vector2f at(moved->position);
                if (panning) {
                    camera.pan(lastDrag, at);
                    state.follow.clear();  // panning stops following
                    glideFrom.reset();
                    lastDrag = at;
                } else if (orbiting) {
                    camera.orbit(-(at.x - lastDrag.x) * ORBIT_RATE, (at.y - lastDrag.y) * ORBIT_RATE);
                    lastDrag = at;
                }
                if (pressing && !dragging) {
                    const sf::Vector2f d = at - pressAt;
                    if (d.x * d.x + d.y * d.y > CLICK_SLOP * CLICK_SLOP) {
                        dragging = true;
                        state.autoOrbit = false;  // the drag sets the velocity
                    }
                }
            } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (ImGui::GetIO().WantCaptureKeyboard) continue;
                switch (key->code) {
                case sf::Keyboard::Key::Space: clock.paused = !clock.paused; break;
                case sf::Keyboard::Key::N: clock.requestStep(); break;
                case sf::Keyboard::Key::Escape:
                    pressing = false;
                    dragging = false;
                    break;
                case sf::Keyboard::Key::F: state.resetViewRequested = true; break;
                case sf::Keyboard::Key::T: state.topViewRequested = true; break;
                default: break;
                }
            }
        }

        const sf::Time elapsed = frameClock.restart();
        const float frameDt = elapsed.asSeconds();
        if (state.neutronSpin) neutronTurns = std::fmod(neutronTurns + NEUTRON_DRAWN_TURNS * frameDt, 1.0);
        ImGui::SFML::Update(window, elapsed);
        mouse = sf::Vector2f(sf::Mouse::getPosition(window));

        // Smooth zoom, toward the cursor or the followed body
        if (std::abs(zoomVelocity) > 0.01f) {
            const double factor = std::pow(1.0 / 0.9, static_cast<double>(zoomVelocity));
            if (state.follow.empty()) camera.zoomAt(mouse, factor);
            else camera.zoom(factor);
            zoomVelocity *= 0.85f;
        }
        // Copy the drag into the sidebar, so the next click repeats it
        if (dragging) {
            double speed = 0.0, angle = 0.0;
            dragLaunch(mouse, speed, angle);
            state.speedKms = static_cast<float>(speed);
            state.angle = static_cast<float>(angle);
        }

        // ------------------------------------------------------------------ JPL Horizons
        if (fetch.valid()) {
            if (fetch.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                horizons::Result result = fetch.get();
                if (result.ok) {
                    solarStart = result.snapshot;
                    horizons::saveCache(cachePath, *solarStart);
                    // Use today's positions, unless the user changed things while waiting
                    if (sim.preset() == Preset::SolarSystem && sim.changeCount() == changesAtFetch) {
                        sim.load(Preset::SolarSystem, &*solarStart);
                        clock.reset();
                    }
                    sourceNote = describeStart();
                } else {
                    sourceNote = "Couldn't get today's positions from JPL Horizons: " + result.error + ". " + describeStart();
                    canRetry = true;
                }
                if (pausedForFetch && clock.paused) clock.paused = false;
                pausedForFetch = false;
            } else {
                sourceNote = "Getting today's positions from JPL Horizons (" + std::to_string(fetchProgress.load()) +
                             " of " + std::to_string(SOLAR_BODY_COUNT) + ")...";
            }
        }

        // ------------------------------------------------------------------ interface
        const sf::Vector2u size = window.getSize();
        const float width = static_cast<float>(size.x), height = static_cast<float>(size.y);
        Stats stats;
        stats.bodies = sim.getBodyCount();
        stats.fps = ImGui::GetIO().Framerate;
        stats.energyDrift = energyDrift;
        stats.momentumDrift = momentumDrift;
        stats.driftHistory = &driftHistory;
        stats.behind = behindTimer > 0.f;
        stats.aheadDays = realTimeAhead;
        stats.sourceNote = sourceNote;
        stats.canRetry = canRetry && !fetch.valid();
        stats.sunTravelled = state.sunSpeedKms * units::KMS_TO_AU_PER_DAY * sim.time();
        stats.clockSlowdown = clockSlowdown;
        stats.clockInBody = clockInBody;
        stats.wavesCarried = wavesCarried;
        // Which black hole Go to jumps to
        bool anyHole = sim.preset() == Preset::SolarSystem;
        std::string holeTarget = anyHole ? ui::SGR_A : "";
        for (const Body& b : sim.getBodies()) {
            if (!b.isBlackHole()) continue;
            anyHole = true;
            if (holeTarget.empty() && b.isNamed()) holeTarget = b.name;
        }
        ui::drawSidebar(state, clock, stats, sim.preset(), sim.getBodies(), sim.getIntegrator().name(), anyHole,
                        holeTarget.empty() ? nullptr : holeTarget.c_str(), SIDEBAR_WIDTH, height - STATUS_HEIGHT);
        ui::drawStatusBar(sim, camera, frame, mouse, clock, height - STATUS_HEIGHT, width, STATUS_HEIGHT);

        // Before any preset loads, since the merger scene starts its pair circular for these settings
        const double relativity = state.relativity ? static_cast<double>(state.relativityScale) : 0.0;
        if (relativity != sim.relativity()) {
            sim.setRelativity(relativity);
            baselineChange = ~0ull;  // the energy changes too, so restart the drift readout
        }
        const double radiation = state.relativity && state.waves ? static_cast<double>(state.wavesScale) : 0.0;
        if (radiation != sim.radiation()) {
            sim.setRadiation(radiation);
            baselineChange = ~0ull;
        }

        if (state.presetRequested >= 0) {
            loadPreset(static_cast<Preset>(state.presetRequested));
            state.presetRequested = -1;
        }
        if (state.integratorRequested >= 0) {
            if (state.integratorRequested == 1) sim.setIntegrator(std::make_unique<IAS15Integrator>());
            else sim.setIntegrator(std::make_unique<VerletIntegrator>());
            state.integratorRequested = -1;
            baselineChange = ~0ull;
        }
        if (state.resetRequested) {
            loadPreset(sim.preset());
            state.resetRequested = false;
        }
        if (state.resetViewRequested) {
            camera.fit(sim.viewRadius());
            if (frame.galactic) state.follow = "Sun";  // in the galaxy view, stay with the Sun
            else state.follow.clear();
            state.resetViewRequested = false;
        }
        if (state.topViewRequested) {
            camera.topView();
            state.topViewRequested = false;
        }
        if (state.retryFetchRequested) {
            state.retryFetchRequested = false;
            if (!fetch.valid()) startFetch();
        }
        if (state.goToNeutronRequested) {
            state.goToNeutronRequested = false;
            // The star the button names: the first neutron star with a name
            for (const Body& b : sim.getBodies()) {
                if (!b.isNeutronStar() || !b.isNamed()) continue;
                state.follow = b.name;
                glideFrom.reset();  // jump straight there
                camera.distance = NEUTRON_VIEW_RADII * b.radius;
                break;
            }
        }
        if (state.goToHoleRequested) {
            state.goToHoleRequested = false;
            // Find the hole's mass and the axis its gas turns around
            double holeMass = 0.0;
            Vector3D holeAxis;
            if (sim.preset() == Preset::SolarSystem && holeTarget == ui::SGR_A) {
                holeMass = galaxy::SGR_A_MASS;
                holeAxis = galaxy::sgrASpinAxis();
            } else {
                for (const Body& b : sim.getBodies()) {
                    if (b.isBlackHole() && !holeTarget.empty() && b.name == holeTarget) {
                        holeMass = b.mass;
                        holeAxis = galaxy::fromEcliptic(b.spinAxis);
                        break;
                    }
                }
            }
            const Vector3D earthward = sim.lookDirection();
            if (holeMass > 0.0 && sim.preset() == Preset::Quasar && holeTarget == quasar::NAME &&
                earthward.lengthSquared() > 0.0) {
                // 3C 273 is looked at the way we see it, from Earth's direction, 12 degrees off its jet
                state.follow = holeTarget;
                glideFrom.reset();
                camera.distance = QUASAR_VIEW_DISTANCE * blackhole::schwarzschildRadiusAU(holeMass);
                const Vector3D d = earthward.normalized();
                camera.setAngles(std::atan2(-d.x, d.y), -std::asin(std::clamp(d.z, -1.0, 1.0)));
            } else if (holeMass > 0.0) {
                state.follow = holeTarget;
                glideFrom.reset();  // jump straight there
                camera.distance = HOLE_VIEW_DISTANCE * blackhole::schwarzschildRadiusAU(holeMass);
                // Look at the disk from just above it, so it lies flat across the picture
                Vector3D axis = frame.fromGalactic(holeAxis);
                if (axis.z < 0.0) axis = -axis;
                const double upright = std::acos(std::min(1.0, axis.z));
                const double tilt = HOLE_VIEW_TILT * units::DEG;
                camera.setAngles(std::atan2(-axis.x, axis.y), upright > tilt ? upright - tilt : upright + tilt);
            }
        }

        // ------------------------------------------------------------------ physics
        const emma::Clock::Report ran = clock.run(sim, static_cast<double>(frameDt));
        behindTimer = ran.behind ? 1.f : std::max(0.f, behindTimer - frameDt);
        realTimeAhead = ran.ahead;
        sim.updateEffects(frameDt);

        // The galaxy view (solar system only)
        frame.galactic = state.galaxyView && sim.preset() == Preset::SolarSystem;
        frame.velocity = galaxy::sunVelocityKms().normalized() * (state.sunSpeedKms * units::KMS_TO_AU_PER_DAY);
        frame.now = sim.time();
        if (frame.galactic != wasGalactic) {
            wasGalactic = frame.galactic;
            if (frame.galactic) {
                // Follow the Sun, looking across its path from a little above
                state.follow = "Sun";
                camera.setAngles(0.5 * units::PI, 25.0 * units::DEG);
            } else {
                state.follow.clear();
                camera.fit(sim.viewRadius());
            }
        }

        // Keep the followed body in the middle of the view
        if (state.follow == ui::SGR_A && sim.preset() == Preset::SolarSystem) {
            aimAt(frame.galacticCenter(), frameDt);
            camera.distance = std::max(camera.distance,
                                       HOLE_MIN_DISTANCE * blackhole::schwarzschildRadiusAU(galaxy::SGR_A_MASS));
        } else if (!state.follow.empty()) {
            const std::vector<Body>& bodies = sim.getBodies();
            const auto followed = std::find_if(bodies.begin(), bodies.end(),
                                               [&state](const Body& b) { return b.name == state.follow; });
            if (followed != bodies.end()) {
                aimAt(frame.place(followed->position), frameDt);
                // Don't zoom inside the body
                const double closest = followed->isBlackHole()
                                           ? HOLE_MIN_DISTANCE * blackhole::schwarzschildRadiusAU(followed->mass)
                                           : FOLLOW_MIN_RADII * followed->radius;
                camera.distance = std::max(camera.distance, closest);
            } else {
                state.follow.clear();
            }
        }
        if (state.follow.empty()) glideFrom.reset();

        // Keep the eye out of every body, as close as following allows. Before, only a followed body
        // kept the camera out: zooming toward the cursor, or while still gliding, went straight in.
        // Zooming into a body stops at its surface and follows it, so it comes to the middle of the view
        {
            const bool zoomingIn = zoomVelocity > 0.01f;
            bool bumped = false;
            std::string bumpedInto;
            for (const Body& b : sim.getBodies()) {
                const double reach = b.isBlackHole()
                                         ? HOLE_MIN_DISTANCE * blackhole::schwarzschildRadiusAU(b.mass)
                                         : FOLLOW_MIN_RADII * b.radius;
                if (camera.keepOutside(frame.place(b.position), reach)) {
                    bumped = true;
                    if (b.isNamed()) bumpedInto = b.name;
                }
            }
            if (sim.preset() == Preset::SolarSystem &&
                camera.keepOutside(frame.galacticCenter(),
                            HOLE_MIN_DISTANCE * blackhole::schwarzschildRadiusAU(galaxy::SGR_A_MASS))) {
                bumped = true;
                bumpedInto = ui::SGR_A;
            }
            if (bumped) {
                zoomVelocity = std::min(zoomVelocity, 0.f);  // stop zooming in; zooming out still works
                if (zoomingIn && state.follow.empty()) startFollowing(bumpedInto);
            }
        }

        // Check energy and momentum a few times a second
        energyTimer += frameDt;
        if (energyTimer >= ENERGY_REFRESH) {
            energyTimer = 0.f;
            // The energy gravitational waves carried off is counted back in, so their drain
            // doesn't look like the integrator's error
            const double energy = sim.totalEnergy() + sim.radiatedEnergy();
            const Vector3D momentum = sim.angularMomentum();
            if (sim.changeCount() != baselineChange) {  // bodies changed: start a new baseline
                baselineChange = sim.changeCount();
                baseEnergy = energy;
                baseMomentum = momentum;
                baseRadiated = sim.radiatedEnergy();
                driftHistory.clear();
            }
            energyDrift = baseEnergy != 0.0 ? (energy - baseEnergy) / std::abs(baseEnergy) : 0.0;
            wavesCarried = baseEnergy != 0.0 ? (sim.radiatedEnergy() - baseRadiated) / std::abs(baseEnergy) : 0.0;
            const double baseMomentumSize = baseMomentum.magnitude();
            momentumDrift = baseMomentumSize > 0.0 ? (momentum - baseMomentum).magnitude() / baseMomentumSize : 0.0;
            driftHistory.push_back(static_cast<float>(energyDrift));
            if (driftHistory.size() > DRIFT_HISTORY) driftHistory.erase(driftHistory.begin());
        }

        // ------------------------------------------------------------------ drawing
        window.clear(Renderer::SPACE_COLOR);
        // Where the camera sees the sky from: the scene's place in the Galaxy plus the camera's own
        // place in the scene, measured from the Sun if the scene has one. Galactic, parsecs from the Sun
        Vector3D observerPc;
        // Where the Galactic center is for the model's Milky Way: Sgr A* where the scene has it as a body,
        // so the S-stars scene's 8,277 pc puts the camera in the middle of the nuclear star cluster; R0
        // toward Galactic +x otherwise, where the solar system's Sgr A* is drawn
        Vector3D centerPc = galaxymodel::defaultCenterPc();
        bool sunIsBody = state.sunSkyEverywhere;
        if (!state.sunSkyEverywhere) {
            Vector3D origin;  // what the scene's place is measured to
            for (const Body& b : sim.getBodies())
                if (b.name == "Sun") {
                    origin = frame.place(b.position);
                    sunIsBody = true;
                }
            const Vector3D eye = camera.target + camera.eyeOffset();
            observerPc = sim.placePc() + frame.toGalactic(eye - origin) / units::AU_PER_PARSEC;
            for (const Body& b : sim.getBodies())
                if (b.name == ui::SGR_A)
                    centerPc = sim.placePc() + frame.toGalactic(frame.place(b.position) - origin) / units::AU_PER_PARSEC;
        }
        renderer.drawStarfield(window, camera, frame, state.skyBrightness, observerPc, centerPc, sunIsBody);
        // Black holes go first, since a ray-traced one covers the whole view
        std::vector<Renderer::BlackHoleSight> sights;
        if (sim.preset() == Preset::SolarSystem) {
            Renderer::BlackHoleSight landmark;
            landmark.center = frame.galacticCenter();
            landmark.mass = galaxy::SGR_A_MASS;
            landmark.axis = galaxy::sgrASpinAxis();
            landmark.name = ui::SGR_A;
            landmark.kind = "Supermassive black hole";
            sights.push_back(landmark);
        }
        for (std::size_t i = 0; i < sim.getBodies().size(); ++i) {
            const Body& b = sim.getBodies()[i];
            if (!b.isBlackHole()) continue;
            Renderer::BlackHoleSight sight;
            sight.center = frame.place(b.position);
            sight.mass = b.mass;
            sight.spin = b.spin;
            sight.axis = galaxy::fromEcliptic(b.spinAxis);
            sight.name = b.name;
            sight.kind = b.description();
            sight.body = static_cast<int>(i);
            // A body on an exact orbit round this hole, Miller's planet, is drawn in its traced picture
            for (std::size_t j = 0; j < sim.getBodies().size(); ++j) {
                const Body& o = sim.getBodies()[j];
                if (!o.pinned || (o.pinned->center - b.position).magnitude() > b.radius) continue;
                sight.orbiter = Renderer::BlackHoleSight::Orbiter{frame.place(o.position),
                                                                  o.pinned->radius / kerr::lengthAU(b.mass),
                                                                  static_cast<int>(j)};
                break;
            }
            sights.push_back(sight);
        }
        // Only ray trace the one that looks biggest
        std::size_t traced = sights.size();
        double biggest = -1.0;
        for (std::size_t k = 0; k < sights.size(); ++k) {
            const double px = Renderer::shadowPixels(camera, sights[k].center, sights[k].mass);
            if (px > biggest) {
                biggest = px;
                traced = k;
            }
        }
        // A neutron star that looks bigger than every hole is ray traced instead, with the
        // nearest other neutron star if it's close, and both are then left out when the bodies are drawn
        const std::vector<Body>& all = sim.getBodies();
        int tracedStar = -1, companionStar = -1;
        double starPixels = -1.0;
        for (std::size_t i = 0; i < all.size(); ++i) {
            const Body& b = all[i];
            if (!b.isNeutronStar()) continue;
            const double px = Renderer::neutronStarPixels(camera, frame.place(b.position), b.mass, b.radius);
            if (px > starPixels) {
                starPixels = px;
                tracedStar = static_cast<int>(i);
            }
        }
        if (tracedStar >= 0 && starPixels > biggest) {
            const Body& b = all[static_cast<std::size_t>(tracedStar)];
            double nearest = Renderer::NEUTRON_PAIR_REACH * b.radius;
            for (std::size_t i = 0; i < all.size(); ++i) {
                if (static_cast<int>(i) == tracedStar || !all[i].isNeutronStar()) continue;
                const double d = (all[i].position - b.position).magnitude();
                if (d < nearest) {
                    nearest = d;
                    companionStar = static_cast<int>(i);
                }
            }
            auto starSight = [&frame](const Body& s) {
                return Renderer::NeutronStarSight::Star{frame.place(s.position), s.mass, s.radius,
                                                        galaxy::fromEcliptic(s.spinAxis),
                                                        galaxy::fromEcliptic(s.velocity)};
            };
            // The star earlier in the list always goes first. Swapping them as the pair turns would
            // count as a change of view, dropping the picture to half resolution, and would jump
            // each star's drawn turn by half a turn
            if (companionStar >= 0 && companionStar < tracedStar) std::swap(tracedStar, companionStar);
            Renderer::NeutronStarSight sight;
            sight.first = starSight(all[static_cast<std::size_t>(tracedStar)]);
            if (companionStar >= 0) sight.second = starSight(all[static_cast<std::size_t>(companionStar)]);
            sight.turns = neutronTurns;
            sight.bendLight = state.neutronBendLight;
            sight.doppler = state.neutronDoppler;
            sight.fieldLines = state.fieldLines;
            sight.glare = state.glare;
            if (renderer.drawNeutronStar(window, camera, frame, sight)) {
                traced = sights.size();  // no hole is traced
            } else {
                tracedStar = -1;
                companionStar = -1;
            }
        } else {
            tracedStar = -1;
        }
        const Renderer::BlackHoleLook look{state.holeLook, state.holeBendLight, state.holeDoppler,
                                           state.holeBrightness};
        std::vector<Renderer::BlackHoleShot> holes;
        if (traced < sights.size()) {
            // 3C 273 gets its jet. Other holes have none
            Renderer::BlackHoleLook tracedLook = look;
            if (state.jet && sim.preset() == Preset::Quasar && sights[traced].name == quasar::NAME) {
                tracedLook.jetLorentz = quasar::JET_LORENTZ;
                tracedLook.jetIndex = quasar::JET_SPECTRAL_INDEX;
            }
            // Gargantua can be drawn the way the film showed it
            if (state.gargantuaLook == 1 && sim.preset() == Preset::Gargantua && sights[traced].name == kerr::NAME)
                tracedLook.filmLook = true;
            holes.push_back(renderer.drawBlackHole(window, camera, frame, tracedLook, sights[traced], true));
        }
        for (std::size_t k = 0; k < sights.size(); ++k)
            if (k != traced) holes.push_back(renderer.drawBlackHole(window, camera, frame, look, sights[k], false));
        lastHoles = holes;
        // A body drawn in a traced hole's picture gets no marker, label or tooltip of its own: in flat space
        // it would sit inside the shadow
        hiddenBody = -1;
        for (const Renderer::BlackHoleShot& h : holes)
            if (h.orbiterDrawn && h.hole.orbiter) hiddenBody = h.hole.orbiter->body;
        clockSlowdown = -1.0;
        // In the galaxy view, zoomed out to the Milky Way, the grid fades so it doesn't lie over it
        double gridOpacity = 1.0;
        if (frame.galactic) {
            const double orbit = (frame.place(Vector3D()) - frame.galacticCenter()).magnitude();
            const double t = (camera.distance / orbit - GRID_FADE_FROM) / (GRID_FADE_TO - GRID_FADE_FROM);
            gridOpacity = 1.0 - std::clamp(t, 0.0, 1.0);
        }
        if (state.showGrid && state.bendGrid) {
            // The masses that bend the grid: the heaviest bodies, plus Sgr A* in the solar system
            std::vector<sheet::Mass> masses;
            if (sim.preset() == Preset::SolarSystem)
                masses.push_back(sheet::Mass{frame.galacticCenter(), galaxy::SGR_A_MASS,
                                             blackhole::schwarzschildRadiusAU(galaxy::SGR_A_MASS)});
            const std::vector<Body>& bodies = sim.getBodies();
            std::vector<std::size_t> heaviest;
            for (std::size_t i = 0; i < bodies.size(); ++i)
                if (bodies[i].mass > 0.0) heaviest.push_back(i);
            const std::size_t keep = std::min(SHEET_MASSES, heaviest.size());
            std::partial_sort(heaviest.begin(), heaviest.begin() + static_cast<std::ptrdiff_t>(keep), heaviest.end(),
                              [&bodies](std::size_t a, std::size_t b) { return bodies[a].mass > bodies[b].mass; });
            for (std::size_t k = 0; k < keep; ++k) {
                const Body& b = bodies[heaviest[k]];
                masses.push_back(sheet::Mass{frame.place(b.position), b.mass, b.radius});
            }
            renderer.drawGrid(window, camera, masses, static_cast<double>(state.gridDepth), gridOpacity);
            // The readout counts the body the middle of the view is in, or nearest to, exactly
            clockSlowdown = masses.empty() ? -1.0 : sheet::clockSlowdownAt(masses, camera.target);
            clockInBody = sheet::insideBody(masses, camera.target);
        } else if (state.showGrid) {
            renderer.drawGrid(window, camera, {}, 0.0, gridOpacity);
        }
        if (state.showTrails) renderer.drawTrails(window, camera, frame, sim.getBodies(), hiddenBody);
        // Surfaces turn with the date (year 2000 if there's no calendar)
        renderer.drawBodies(window, camera, frame, sim.getBodies(),
                            sim.hasCalendar() ? sim.epoch() + sim.time() : units::J2000_JD,
                            tracedStar >= 0 ? tracedStar : hiddenBody, companionStar);
        renderer.drawFlashes(window, camera, frame, sim.flashes);
        // 3C 273's light and its jet as a beam, whenever the hole isn't ray traced up close
        if (sim.preset() == Preset::Quasar)
            for (const Renderer::BlackHoleShot& h : holes)
                if (h.hole.name == quasar::NAME && !h.rayTraced) {
                    if (state.jet)
                        renderer.drawJetBeam(window, camera, h.hole.center,
                                             frame.fromGalactic(h.hole.axis).normalized(), quasar::JET_LORENTZ,
                                             quasar::JET_SPECTRAL_INDEX, JET_BEAM_PC * units::AU_PER_PARSEC);
                    renderer.drawQuasarGlow(window, camera, h.hole.center);
                }
        if (frame.galactic && frame.velocity.lengthSquared() > 0.0) {
            const sf::Color pathColor(217, 207, 255, 140);
            const Vector3D sun = frame.place(Vector3D());
            const Vector3D heading = frame.heading();
            const Vector3D fromCenter = sun - frame.galacticCenter();
            if (camera.distance < SUN_ORBIT_FROM * fromCenter.magnitude()) {
                // Zoomed in, the Sun's path is straight for as far as the view reaches: an arrow the way it's heading
                const Vector3D to = sun + heading.normalized() * (0.6 * camera.distance);
                renderer.drawRay(window, camera, sun, to, pathColor);
                ui::drawTag(camera, to, "Sun's direction of motion");
            } else {
                // Zoomed out, its whole orbit: the circle the galaxy view carries it along, round Sgr A*
                // through the Sun, turning the way it moves, and a short arrow at the Sun the way it goes
                const Vector3D axis = fromCenter.cross(heading).normalized();
                const Vector3D ahead = axis.cross(fromCenter);  // as long as the radius, along the motion
                const Vector3D center = frame.galacticCenter();
                Vector3D prev = sun;
                for (int k = 1; k <= SUN_ORBIT_PIECES; ++k) {
                    const double a = 2.0 * units::PI * k / SUN_ORBIT_PIECES;
                    const Vector3D point = center + fromCenter * std::cos(a) + ahead * std::sin(a);
                    renderer.drawRay(window, camera, prev, point, pathColor);
                    prev = point;
                }
                // Which way it goes: an arrow along the circle itself, from the Sun a little way round
                const Vector3D tip = center + fromCenter * std::cos(SUN_ARROW_RADIANS) + ahead * std::sin(SUN_ARROW_RADIANS);
                const std::optional<sf::Vector2f> from = camera.toScreen(sun), to = camera.toScreen(tip);
                if (from && to) renderer.drawArrow(window, *from, *to, sf::Color(217, 207, 255, 220));
                ui::drawTag(camera, tip, "Sun's direction of motion");
                // One lap, at the galaxy view's speed and radius
                const double lapYears = 2.0 * units::PI * fromCenter.magnitude() / heading.magnitude() / units::DAYS_PER_YEAR;
                char lap[96];
                std::snprintf(lap, sizeof lap, "Sun's orbit: %.0f million years a lap", lapYears / 1e6);
                ui::drawTag(camera, center - fromCenter, lap);
            }
        }

        // Preview of the next body: ghost, arrow and predicted path
        const bool hovering = !pressing && !panning && !orbiting && inViewport(mouse);
        const sf::Vector2f anchor = pressing ? pressAt : mouse;
        // No preview over a body, since clicking there selects it
        const bool onBody = pressing ? pressOnBody && !dragging : hovering && !nameUnder(mouse).empty();
        // In the galaxy view clicks land on the ecliptic, not on the grid, so show it while placing
        if (frame.galactic && (pressing || hovering) && !onBody)
            renderer.drawPlane(window, camera, frame.direction(Vector3D(1.0, 0.0, 0.0)),
                               frame.direction(Vector3D(0.0, 1.0, 0.0)), ECLIPTIC_COLOR);
        const std::optional<Vector3D> at = (pressing || hovering) && !onBody ? pickSimulation(anchor) : std::nullopt;
        if (at) {
            double speed = state.speedKms, angle = state.angle;
            if (dragging) dragLaunch(mouse, speed, angle);
            const Vector3D velocity = launchVelocity(*at, speed, angle);
            const Body ghost = ui::spawnBody(state, *at, velocity);
            const Vector3D shown = frame.place(*at);  // where the picture has it

            if (state.showPath) {
                // Each point is drawn where the picture has it at its own time. In the galaxy view that's
                // where the Sun has carried it by then, so the path runs ahead of the Sun like a
                // trail runs behind it
                const std::vector<TrailPoint> path = sim.predictPath(*at, velocity);
                std::vector<Vector3D> shownPath;
                shownPath.reserve(path.size());
                for (const TrailPoint& point : path) shownPath.push_back(frame.place(point.position, point.time));
                renderer.drawPath(window, camera, shownPath, ghost.color);
            }
            renderer.drawGhost(window, anchor,
                               Renderer::screenRadius(ghost.mass, ghost.radius, camera.pxPerAUAt(shown)), ghost.color);

            // The velocity arrow: its length shows the speed
            const int host = sim.dominantBody(*at);
            const Vector3D relative =
                velocity - (host >= 0 ? sim.getBodies()[static_cast<std::size_t>(host)].velocity : Vector3D());
            const double kms = relative.magnitude() / units::KMS_TO_AU_PER_DAY;
            const std::optional<sf::Vector2f> from = camera.toScreen(shown);
            const std::optional<sf::Vector2f> ahead =
                camera.toScreen(shown + frame.direction(relative.normalized()) * (1e-3 * camera.distance));
            if (kms > 0.05 && from && ahead) {
                const sf::Vector2f d = *ahead - *from;
                const float len = std::hypot(d.x, d.y);
                if (len > 0.f) {
                    const sf::Vector2f tip = anchor + d * (static_cast<float>(kms / KMS_PER_PIXEL) / len);
                    renderer.drawArrow(window, anchor, tip, dragging ? ARROW_COLOR : sf::Color(217, 207, 255, 150));
                }
            }
            if (dragging) ui::drawLaunchReadout(mouse, speed, angle);
        }

        // Names on the sky, under the bodies' labels. Not while a ray-traced picture fills the view:
        // there the sky is bent, and a name would point where something would be without the bending
        const bool bentView =
            tracedStar >= 0 || std::any_of(holes.begin(), holes.end(),
                                           [](const Renderer::BlackHoleShot& h) { return h.rayTraced; });
        if (state.skyNames && state.skyBrightness > 0.f && !bentView &&
            observerPc.magnitude() < SKY_NAMES_REACH_PC)
            ui::drawSkyLabels(camera, frame);

        if (state.showLabels) {
            ui::drawLabels(camera, frame, sim.getBodies(), hiddenBody);
            for (const Renderer::BlackHoleShot& h : holes) ui::drawBlackHoleLabel(camera, h);
        }
        if (hovering) {
            // A body in front of a black hole gets the tooltip
            const Renderer::BlackHoleShot* overHole = nullptr;
            if (ui::bodyAt(sim.getBodies(), camera, frame, mouse, hiddenBody) < 0)
                for (const Renderer::BlackHoleShot& h : holes)
                    if (ui::overBlackHole(h, mouse)) {
                        overHole = &h;
                        break;
                    }
            if (overHole) ui::drawBlackHoleTooltip(*overHole, holeWhere(*overHole));
            else ui::drawBodyTooltip(sim, camera, frame, mouse, hiddenBody);
        }

        ImGui::SFML::Render(window);
        window.display();
    }

    fetchCancel = true;  // stop any download that's still running
    ImGui::SFML::Shutdown();
    return 0;
}
