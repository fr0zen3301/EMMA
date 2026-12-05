// Tests for the camera, the galaxy view and the bent grid. No window opens.
// Run them all:  ctest --test-dir build -C Release --output-on-failure
// Run one:       build/Release/view_tests camera_round_trip

#include "Camera.hpp"
#include "SceneFrame.hpp"
#include "SpacetimeSheet.hpp"
#include "emma/Constants.hpp"
#include "emma/Galaxy.hpp"
#include "emma/Vector3D.hpp"
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <optional>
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

double relative(double value, double reference) {
    return std::abs((value - reference) / reference);
}

double relative(const Vector3D& value, const Vector3D& reference) {
    return (value - reference).magnitude() / reference.magnitude();
}

bool same(const Vector3D& a, const Vector3D& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

double pixelsApart(sf::Vector2f a, sf::Vector2f b) {
    return std::hypot(static_cast<double>(a.x - b.x), static_cast<double>(a.y - b.y));
}

// A camera set up like the app's
Camera makeCamera(double yawDeg, double pitchDeg) {
    Camera camera;
    camera.viewport = sf::FloatRect({300.f, 0.f}, {1300.f, 860.f});
    camera.target = Vector3D(1.0, -0.4, 0.02);
    camera.distance = 3.0;
    camera.setAngles(yawDeg * units::DEG, pitchDeg * units::DEG);
    return camera;
}

// A pixel dx, dy from the middle of the view (positive dy is down)
sf::Vector2f pixel(const Camera& camera, double dx, double dy) {
    const sf::Vector2f m = camera.middle();
    return sf::Vector2f(static_cast<float>(m.x + dx), static_cast<float>(m.y + dy));
}

// ---------------------------------------------------------------------------

void testCameraRoundTrip() {
    // A point drawn on screen and clicked again should come back to the same place.
    // Pixels are rounded, so allow a tiny error
    const double yaws[] = {0.0, 37.0, -120.0, 179.0};
    const double pitches[] = {90.0, 60.0, 25.0, 10.0, -40.0};
    const Vector3D offsets[] = {{0.0, 0.0}, {0.7, 0.2}, {-0.5, 0.9}, {0.3, -1.0}, {-1.0, -0.6}};

    double worst = 0.0;
    int count = 0;
    for (const double yaw : yaws) {
        for (const double pitch : pitches) {
            const Camera camera = makeCamera(yaw, pitch);

            const std::optional<sf::Vector2f> middle = camera.toScreen(camera.target);
            CHECK(middle && pixelsApart(*middle, camera.middle()) < 1e-3,
                  "yaw %.0f, pitch %.0f: the target isn't drawn in the middle of the view", yaw, pitch);

            for (const Vector3D& offset : offsets) {
                const Vector3D p = camera.target + offset;  // a point on the grid
                const std::optional<sf::Vector2f> s = camera.toScreen(p);
                CHECK(s.has_value(), "yaw %.0f, pitch %.0f: grid point %+.1f, %+.1f is behind the eye", yaw, pitch,
                      offset.x, offset.y);
                if (!s) continue;
                const std::optional<Vector3D> q = camera.pick(*s);
                CHECK(q.has_value(), "yaw %.0f, pitch %.0f: picking missed grid point %+.1f, %+.1f", yaw, pitch,
                      offset.x, offset.y);
                if (!q) continue;
                const double error = (*q - p).magnitude() / camera.distance;
                worst = std::max(worst, error);
                ++count;
                CHECK(error < 1e-5, "yaw %.0f, pitch %.0f: grid point %+.1f, %+.1f came back %.2e distances away",
                      yaw, pitch, offset.x, offset.y, error);
            }
        }
    }
    std::printf("  %d grid points, worst round trip %.2e of the viewing distance\n", count, worst);
}

void testCameraClip() {
    const Camera camera = makeCamera(30.0, 45.0);
    const double nearPlane = Camera::NEAR * camera.distance;

    // All in front: unchanged
    Vector3D a(0.1, 0.2, 2.0), b(-0.3, 0.5, 3.0);
    CHECK(camera.clip(a, b), "a segment in front of the eye was dropped");
    CHECK(same(a, Vector3D(0.1, 0.2, 2.0)) && same(b, Vector3D(-0.3, 0.5, 3.0)),
          "a segment in front of the eye was changed");

    // Partly behind: the end behind gets cut back, the end in front stays put
    const Vector3D behind(0.4, -0.2, -1.0), front(0.1, 0.3, 2.0);
    const Vector3D along = behind - front;
    for (int order = 0; order < 2; ++order) {
        Vector3D first = order == 0 ? behind : front;
        Vector3D second = order == 0 ? front : behind;
        CHECK(camera.clip(first, second), "a segment crossing the near plane was dropped");
        const Vector3D& cut = order == 0 ? first : second;
        const Vector3D& kept = order == 0 ? second : first;
        CHECK(same(kept, front), "the end in front of the eye moved");
        CHECK(std::abs(cut.z - nearPlane) < 1e-12 * camera.distance, "cut at depth %.6e, the near plane is at %.6e",
              cut.z, nearPlane);
        // The cut point should still be on the original line
        const double off = (cut - front).cross(along).magnitude() / along.lengthSquared();
        CHECK(off < 1e-12, "the cut point is %.2e of the segment's length off the line", off);
    }

    // All behind: nothing left to draw
    Vector3D c(0.2, 0.1, -0.5), d(-0.1, 0.4, 0.5 * nearPlane);
    CHECK(!camera.clip(c, d), "a segment entirely behind the near plane was kept");
}

void testCameraZoom() {
    Camera camera = makeCamera(30.0, 40.0);
    const sf::Vector2f cursor = pixel(camera, 210.0, -95.0);
    const std::optional<Vector3D> before = camera.pick(cursor);
    CHECK(before.has_value(), "the cursor isn't over the grid");
    if (!before) return;

    // Zooming in and out keeps the point under the cursor in place
    const double factors[] = {2.0, 0.5};
    const double distances[] = {1.5, 3.0};
    for (int i = 0; i < 2; ++i) {
        camera.zoomAt(cursor, factors[i]);
        CHECK(relative(camera.distance, distances[i]) < 1e-15, "zooming by %.1f left the distance at %.17g",
              factors[i], camera.distance);
        const std::optional<Vector3D> after = camera.pick(cursor);
        CHECK(after && (*after - *before).magnitude() < 1e-9 * camera.distance,
              "zooming by %.1f moved the grid point under the cursor", factors[i]);
    }

    // Zoom stops at its limits
    camera.zoom(1e30);
    CHECK(camera.distance == Camera::MIN_DISTANCE, "zoomed in to %.3e AU, the limit is %.3e", camera.distance,
          Camera::MIN_DISTANCE);
    camera.zoom(1e-30);
    CHECK(camera.distance == Camera::MAX_DISTANCE, "zoomed out to %.3e AU, the limit is %.3e", camera.distance,
          Camera::MAX_DISTANCE);
}

void testCameraPan() {
    // Dragging the grid: the point under the cursor follows it
    Camera camera = makeCamera(-70.0, 35.0);
    const sf::Vector2f from = pixel(camera, -150.0, 60.0), to = pixel(camera, -110.0, 35.0);
    const std::optional<Vector3D> grabbed = camera.pick(from);
    CHECK(grabbed.has_value(), "the cursor isn't over the grid");
    if (!grabbed) return;
    camera.pan(from, to);
    const std::optional<Vector3D> under = camera.pick(to);
    CHECK(under && (*under - *grabbed).magnitude() < 1e-9 * camera.distance,
          "after panning, the grabbed grid point isn't under the cursor");
    CHECK(std::abs(camera.target.z - 0.02) < 1e-14, "panning moved the grid to height %.17g", camera.target.z);

    // Near the horizon, dragging slides the view by a fixed amount instead
    Camera low = makeCamera(-70.0, 3.0);
    const sf::Vector2f skyFrom = pixel(low, 0.0, -300.0), skyTo = pixel(low, 30.0, -260.0);
    CHECK(!low.pick(skyFrom), "a pixel above the horizon landed on the grid");
    const Vector3D start = low.target;
    low.pan(skyFrom, skyTo);
    const Vector3D moved = low.target - start;
    const double expected = 50.0 * low.distance / low.focal();  // a 30 by 40 pixel drag
    CHECK(moved.z == 0.0, "sliding changed the grid's height by %.3e AU", moved.z);
    CHECK(relative(moved.magnitude(), expected) < 1e-9, "slid %.6e AU for a 50 pixel drag, expected %.6e",
          moved.magnitude(), expected);
}

void testCameraPickMisses() {
    // Looking edge-on at the grid, a click can't land on it
    const Camera edgeOn = makeCamera(25.0, 0.0);
    CHECK(!edgeOn.pick(edgeOn.middle()), "edge-on, the middle of the view landed on the grid");

    // Above the horizon there's no grid to click
    const Camera tilted = makeCamera(25.0, 20.0);
    const double horizon = -tilted.focal() * std::tan(20.0 * units::DEG);
    CHECK(!tilted.pick(pixel(tilted, 0.0, 1.5 * horizon)), "a pixel above the horizon landed on the grid");

    // Just under the horizon the grid is too far away to count. Halfway down, it isn't
    const Camera low = makeCamera(25.0, 2.0);
    const double lowHorizon = -low.focal() * std::tan(2.0 * units::DEG);
    const std::optional<Vector3D> beyond = low.pick(pixel(low, 0.0, (1.0 - 1e-4) * lowHorizon));
    CHECK(!beyond, "a pick at the horizon landed %.0f distances away",
          beyond ? (*beyond - low.target).magnitude() / low.distance : 0.0);
    const std::optional<Vector3D> ahead = low.pick(pixel(low, 0.0, 0.5 * lowHorizon));
    const double expected = low.distance / std::cos(2.0 * units::DEG);
    CHECK(ahead && relative((*ahead - low.target).magnitude(), expected) < 1e-3,
          "halfway to the horizon, the pick didn't land one distance ahead");
}

void testCameraFit() {
    // Fit view centers the view and fits the radius into the short side
    Camera camera = makeCamera(0.0, 90.0);
    camera.fit(5.0);
    CHECK(same(camera.target, Vector3D()), "fit left the target at %.3g, %.3g, %.3g", camera.target.x,
          camera.target.y, camera.target.z);
    const double half = 0.5 * std::min(camera.viewport.size.x, camera.viewport.size.y);
    CHECK(relative(camera.pxPerAU() * 5.0, half) < 1e-12, "5 AU covers %.6f pixels, half the short side is %.1f",
          camera.pxPerAU() * 5.0, half);

    const sf::Vector2f m = camera.middle();
    const std::optional<sf::Vector2f> edge = camera.toScreen(Vector3D(0.0, 5.0, 0.0));
    CHECK(edge && std::abs(edge->x - m.x) < 0.01 && std::abs((m.y - edge->y) - half) < 0.01,
          "5 AU up the screen didn't reach the top edge of the view");
}

// The worst draw-then-click error over a few points, or -1 if one fails
double worstRoundTrip(const Camera& camera) {
    const Vector3D offsets[] = {{0.0, 0.0}, {0.3, 0.2}, {-0.25, 0.1}, {0.1, -0.3}};
    double worst = 0.0;
    for (const Vector3D& offset : offsets) {
        const Vector3D p = camera.target + offset * camera.distance;
        const std::optional<sf::Vector2f> s = camera.toScreen(p);
        const std::optional<Vector3D> q = s ? camera.pick(*s) : std::nullopt;
        if (!q) return -1.0;
        worst = std::max(worst, (*q - p).magnitude() / camera.distance);
    }
    return worst;
}

void testCameraGalacticScale() {
    // Zoomed all the way out, the Galactic center is in view
    Camera wide = makeCamera(0.0, 90.0);
    wide.target = Vector3D();
    wide.zoom(1e-30);  // as far out as it goes
    const Vector3D center(galaxy::R0_AU, 0.0, 0.0);
    const std::optional<sf::Vector2f> at = wide.toScreen(center);
    CHECK(at && wide.viewport.contains(*at), "zoomed all the way out, the Galactic center is out of view");
    const double wideError = worstRoundTrip(wide);
    CHECK(wideError >= 0.0 && wideError < 1e-5, "zoomed all the way out, the round trip is off by %.2e of the distance",
          wideError);

    // Zoomed in close to the Galactic center, very far from the origin, clicks still work
    Camera close = makeCamera(30.0, 50.0);
    close.target = center;
    close.distance = 0.01;
    const double closeError = worstRoundTrip(close);
    std::printf("  round trip off by %.1e of the distance at 48 kpc, %.1e at 0.01 AU near the Galactic center\n",
                wideError, closeError);
    CHECK(closeError >= 0.0 && closeError < 1e-3, "0.01 AU from the Galactic center, the round trip is off by %.2e",
          closeError);
}

void testSunPath() {
    const Vector3D p(0.4, -1.1, 0.03);  // AU: some point in the solar system
    const double year = units::DAYS_PER_YEAR;
    SceneFrame frame;
    frame.velocity = galaxy::sunVelocityKms() * units::KMS_TO_AU_PER_DAY;

    // The normal view doesn't move anything
    CHECK(same(frame.place(p, 1e6 * year), p), "the normal view moved a point");

    // After a year, the Sun's path is still almost straight
    frame.galactic = true;
    const Vector3D r = galaxy::fromEcliptic(p);
    const double offLine = (frame.place(p, year) - (r + frame.velocity * year)).magnitude();
    CHECK(offLine < 1e-5, "a year in, the path is %.2e AU off the straight line", offLine);

    // After 10,000 years, it has curved about 80 AU toward the Galactic center
    const double t = 1e4 * year;
    const Vector3D bend = frame.place(p, t) - (r + frame.velocity * t);
    const double theta = frame.velocity.y * t / galaxy::R0_AU;
    const double sagitta = 0.5 * galaxy::R0_AU * theta * theta;
    std::printf("  after 10,000 years the path has bent %.1f AU toward the Galactic center\n", bend.x);
    CHECK(bend.x > 0.0 && relative(bend.magnitude(), sagitta) < 1e-3,
          "after 10,000 years the path bent %.1f AU, expected %.1f AU toward the center", bend.magnitude(), sagitta);

    // A quarter of the way round the Galaxy, the Sun is where it should be and heading the right way
    SceneFrame circling;
    circling.galactic = true;
    circling.velocity = Vector3D(0.0, frame.velocity.y, 0.0);
    circling.now = 0.5 * units::PI * galaxy::R0_AU / circling.velocity.y;
    const Vector3D sun = circling.place(Vector3D());
    CHECK(relative(sun, Vector3D(galaxy::R0_AU, galaxy::R0_AU, 0.0)) < 1e-12,
          "a quarter of the way round, the Sun is at %.6e, %.6e, %.6e AU", sun.x, sun.y, sun.z);
    CHECK(relative(circling.heading(), Vector3D(circling.velocity.y, 0.0, 0.0)) < 1e-12,
          "a quarter of the way round, the Sun isn't heading along +x");

    // heading() should match the path's actual direction
    frame.now = 1e6 * year;
    const double h = 1.0;  // day
    const Vector3D slope = (frame.place(Vector3D(), frame.now + h) - frame.place(Vector3D(), frame.now - h)) / (2.0 * h);
    CHECK(relative(slope, frame.heading()) < 1e-6, "a million years in, heading() is %.2e off the path's direction",
          relative(slope, frame.heading()));
}

// ---------------------------------------------------------------------------
// The bent grid's math (SpacetimeSheet.hpp)

void testSheetClocks() {
    // How much slower clocks run, against known values: on the Sun, at 1 AU, and on Earth
    const std::vector<sheet::Mass> sun = {sheet::Mass{Vector3D(), 1.0, units::SOLAR_RADIUS_AU}};
    const std::vector<sheet::Mass> earth = {sheet::Mass{Vector3D(), units::EARTH_MASS, units::EARTH_RADIUS_AU}};
    const double surface = sheet::clockSlowdown(sheet::depthAt(sun, Vector3D(units::SOLAR_RADIUS_AU, 0.0)));
    const double orbit = sheet::clockSlowdown(sheet::depthAt(sun, Vector3D(1.0, 0.0)));
    const double ground = sheet::clockSlowdown(sheet::depthAt(earth, Vector3D(0.0, units::EARTH_RADIUS_AU)));
    std::printf("  clocks lose %.4e on the Sun, %.4e at 1 AU, %.4e on Earth\n", surface, orbit, ground);
    CHECK(relative(surface, 2.1225e-6) < 1e-3, "a clock on the Sun's surface loses %.4e, expected 2.1225e-6", surface);
    CHECK(relative(orbit, 9.8706e-9) < 1e-3, "a clock 1 AU from the Sun loses %.4e, expected 9.8706e-9", orbit);
    CHECK(relative(ground, 6.961e-10) < 2e-3, "a clock on Earth loses %.4e, expected 6.961e-10", ground);

    // Near a black hole: exact at 1.5 Rs, and stopped at the horizon and inside it
    const double rs = 2.0 * sheet::GM_PER_C2 * 10.0;
    const std::vector<sheet::Mass> hole = {sheet::Mass{Vector3D(), 10.0, rs}};
    const double near = sheet::clockSlowdown(sheet::depthAt(hole, Vector3D(1.5 * rs, 0.0)));
    CHECK(relative(near, 1.0 - std::sqrt(1.0 / 3.0)) < 1e-12, "at 1.5 Rs a clock loses %.12f, expected %.12f", near,
          1.0 - std::sqrt(1.0 / 3.0));
    CHECK(sheet::clockSlowdown(sheet::depthAt(hole, Vector3D(rs, 0.0))) == 1.0, "at the horizon a clock still ticks");
    CHECK(sheet::clockSlowdown(sheet::depthAt(hole, Vector3D(0.5 * rs, 0.0))) == 1.0, "inside the horizon a clock ticks");
}

void testSheetBall() {
    // Inside a body, the well joins the outside smoothly and stays finite at the center
    const double m = 3.0, s = 0.2;
    const double below = s * (1.0 - 1e-9), above = s * (1.0 + 1e-9);
    CHECK(relative(sheet::well(m, below, s), sheet::well(m, above, s)) < 1e-8, "the well jumps at the surface");
    CHECK(relative(sheet::wellSlope(m, Vector3D(below, 0.0), s), sheet::wellSlope(m, Vector3D(above, 0.0), s)) < 1e-8,
          "the well's slope jumps at the surface");
    CHECK(relative(sheet::well(m, 0.0, s), 1.5 * sheet::GM_PER_C2 * m / s) < 1e-15, "the center isn't 1.5 G M / (c^2 R)");

    // The slope matches the well, inside and out
    for (const double r : {0.5 * s, 2.0 * s}) {
        const double h = 1e-6 * s;
        const double numeric = (sheet::well(m, r + h, s) - sheet::well(m, r - h, s)) / (2.0 * h);
        const double slope = sheet::wellSlope(m, Vector3D(r, 0.0), s).x;
        CHECK(relative(slope, numeric) < 1e-6, "at r = %.2f the slope is %.6e, the well's gradient %.6e", r, slope,
              numeric);
    }
}

void testSheetFalling() {
    // Falling at 1 AU from the Sun, the even pull disappears and only the tide is left: the
    // sheet dips toward the Sun and rises to the sides
    const std::vector<sheet::Mass> sun = {sheet::Mass{Vector3D(), 1.0, units::SOLAR_RADIUS_AU}};
    const Vector3D at(1.0, 0.0);
    const sheet::FallingFrame falling = sheet::fallingAt(sun, at);
    const double psi = falling.level, d = 0.005;
    CHECK(sheet::dip(sun, falling, at) == 0.0, "the falling point isn't at the sheet's zero");

    const double along = sheet::dip(sun, falling, at + Vector3D(d, 0.0));
    const double across = sheet::dip(sun, falling, at + Vector3D(0.0, d));
    const double tilt = std::abs(falling.slope.dot(Vector3D(d, 0.0)));
    std::printf("  0.005 AU from the falling point: dip %.3e along, %.3e across; the slope would be %.3e\n", along,
                across, tilt);
    CHECK(relative(along, psi * d * d) < 0.02, "along the line to the Sun the sheet dips %.3e, expected %.3e", along,
          psi * d * d);
    CHECK(relative(across, -0.5 * psi * d * d) < 0.02, "across it the sheet rises %.3e, expected %.3e", across,
          -0.5 * psi * d * d);
    CHECK(std::abs(along) < 0.01 * tilt, "the tide %.3e isn't far below the slope %.3e it replaces", along, tilt);
}

void testSheetCenterClock() {
    // Inside a ball of even density, Schwarzschild's interior solution meets sqrt(1 - Rs/R) at the
    // surface, and at Buchdahl's limit, Rs/R = 8/9, the clock at the center stops
    for (const double x : {1e-6, 0.359, 0.566})
        CHECK(std::abs(sheet::evenBallRate(x, 1.0) - std::sqrt(1.0 - x)) < 1e-15,
              "at Rs/R = %.3g the surface rate is %.15f, outside it's %.15f", x, sheet::evenBallRate(x, 1.0),
              std::sqrt(1.0 - x));
    CHECK(sheet::evenBallRate(sheet::BUCHDAHL, 0.0) < 1e-12, "at Buchdahl's limit the center's clock runs at %.3e",
          sheet::evenBallRate(sheet::BUCHDAHL, 0.0));

    // A 1.46 Msun neutron star, 12 km in radius. At its center a clock runs 29.94% slow; the
    // weak-field ball EMMA used before said 32.10%. On its surface, 19.96%
    const double km = 1.0 / units::KM_PER_AU;
    const std::vector<sheet::Mass> star = {sheet::Mass{Vector3D(), 1.46, 12.0 * km}};
    const double center = sheet::clockSlowdownAt(star, Vector3D());
    const double weak = sheet::clockSlowdown(sheet::depthAt(star, Vector3D()));
    const double surface = sheet::clockSlowdownAt(star, Vector3D(12.0 * km, 0.0));
    std::printf("  1.46 Msun neutron star: %.2f%% slow at the center (weak-field ball %.2f%%), %.2f%% at the surface\n",
                100.0 * center, 100.0 * weak, 100.0 * surface);
    CHECK(std::abs(center - 0.29936) < 1e-4, "at the star's center a clock is %.5f slow, expected 0.29936", center);
    CHECK(std::abs(weak - 0.32101) < 1e-4, "the weak-field ball gives %.5f, expected 0.32101", weak);
    CHECK(std::abs(surface - 0.19957) < 1e-4, "on the star's surface a clock is %.5f slow, expected 0.19957", surface);

    // The Sun is weak enough that both ways agree
    const std::vector<sheet::Mass> sun = {sheet::Mass{Vector3D(), 1.0, units::SOLAR_RADIUS_AU}};
    const double sunExact = sheet::clockSlowdownAt(sun, Vector3D());
    const double sunWeak = sheet::clockSlowdown(sheet::depthAt(sun, Vector3D()));
    std::printf("  the Sun's center: %.5e slow, %.5e with the weak-field ball\n", sunExact, sunWeak);
    CHECK(relative(sunExact, sunWeak) < 1e-3, "at the Sun's center the two ways give %.5e and %.5e", sunExact, sunWeak);

    // With a companion 100 km away, the star the clock is in is counted exactly and the
    // companion's well is added on top
    const std::vector<sheet::Mass> pair = {star[0], sheet::Mass{Vector3D(100.0 * km, 0.0), 1.27, 12.0 * km}};
    const double both = sheet::clockSlowdownAt(pair, Vector3D());
    const double expected = 1.0 - (1.0 - center) * std::sqrt(1.0 - 2.0 * sheet::GM_PER_C2 * 1.27 / (100.0 * km));
    CHECK(relative(both, expected) < 1e-12, "with a companion the center clock is %.6f slow, expected %.6f", both,
          expected);
    CHECK(sheet::insideBody(pair, Vector3D()) && !sheet::insideBody(pair, Vector3D(50.0 * km, 0.0)),
          "insideBody got the star's center or the point between the stars wrong");

    // A black hole is unchanged: exact outside, stopped at the horizon and inside it
    const double rs = 2.0 * sheet::GM_PER_C2 * 10.0;
    const std::vector<sheet::Mass> hole = {sheet::Mass{Vector3D(), 10.0, rs}};
    const double near = sheet::clockSlowdownAt(hole, Vector3D(1.5 * rs, 0.0));
    CHECK(relative(near, 1.0 - std::sqrt(1.0 / 3.0)) < 1e-12, "at 1.5 Rs a clock loses %.12f, expected %.12f", near,
          1.0 - std::sqrt(1.0 / 3.0));
    CHECK(sheet::clockSlowdownAt(hole, Vector3D(rs, 0.0)) == 1.0 &&
              sheet::clockSlowdownAt(hole, Vector3D(0.5 * rs, 0.0)) == 1.0,
          "at or inside the horizon a clock still ticks");
    CHECK(!sheet::insideBody(hole, Vector3D(0.5 * rs, 0.0)), "inside a horizon was taken for inside a body");
}

// What the sky map shows around Galactic longitude l and latitude b, over a patch radiusDeg across in
// latitude and as wide in angle in longitude. Brightness is the average of red, green and blue, 0 to 255
struct SkyPatch {
    double brightest = 0.0;  // the brightest texel
    double mean = 0.0;       // the average brightness
    double redness = 0.0;    // the average of red minus the average of green and blue
};

SkyPatch measureSky(const sf::Image& image, double l, double b, double radiusDeg) {
    const sf::Vector2u size = image.getSize();
    const int width = static_cast<int>(size.x), height = static_cast<int>(size.y);
    // EMMA's layout: the Galactic center in the middle, longitude growing to the right, +90 at the top
    const double lWrapped = std::remainder(l, 360.0);
    const int cx = static_cast<int>((lWrapped / 360.0 + 0.5) * width);
    const int cy = static_cast<int>((0.5 - b / 180.0) * height);
    const double perDegree = width / 360.0;
    const int ry = std::max(1, static_cast<int>(radiusDeg * perDegree));
    // A degree of longitude is cos b degrees on the sky, so the patch is wider in texels away from b = 0
    const int rx = std::min(width / 2, std::max(1, static_cast<int>(ry / std::cos(b * units::DEG))));

    SkyPatch patch;
    double sum = 0.0, red = 0.0;
    int count = 0;
    for (int dy = -ry; dy <= ry; ++dy) {
        const int y = cy + dy;
        if (y < 0 || y >= height) continue;
        for (int dx = -rx; dx <= rx; ++dx) {
            const int x = ((cx + dx) % width + width) % width;  // longitude wraps round
            const sf::Color c = image.getPixel(sf::Vector2u(static_cast<unsigned>(x), static_cast<unsigned>(y)));
            const double value = (c.r + c.g + c.b) / 3.0;
            patch.brightest = std::max(patch.brightest, value);
            sum += value;
            red += c.r - 0.5 * (c.g + c.b);
            ++count;
        }
    }
    if (count > 0) {
        patch.mean = sum / count;
        patch.redness = red / count;
    }
    return patch;
}

void testSkyOrientation() {
    // Known things on the sky map EMMA loads, each where it belongs and not at its mirror image across
    // l = 0. A sky read the wrong way round, or shifted, fails all of them
    sf::Image image;
    const std::string path = std::string(EMMA_SOURCE_DIR) + "/textures/sky.jpg";
    const bool loaded = image.loadFromFile(path);
    CHECK(loaded, "couldn't load %s", path.c_str());
    if (!loaded) return;
    std::printf("  %s: %u x %u\n", path.c_str(), image.getSize().x, image.getSize().y);
    CHECK(image.getSize().x == 2 * image.getSize().y, "the map is %u x %u, not twice as wide as it's tall",
          image.getSize().x, image.getSize().y);

    enum class Kind { Star, Cloud, Red };
    struct Mark {
        const char* name;
        double l, b;  // Galactic longitude and latitude, degrees
        Kind kind;
    };
    // Sirius from SIMBAD; the Magellanic Clouds from NED. The Orion Nebula's place is worked out from its
    // right ascension and declination, the same way the sky image was made, so it checks the color, not the position
    const std::vector<Mark> marks = {
        {"Sirius", 227.23, -8.89, Kind::Star},
        {"Large Magellanic Cloud", 280.5, -32.9, Kind::Cloud},
        {"Small Magellanic Cloud", 302.8, -44.3, Kind::Cloud},
        {"Orion Nebula", 209.04, -19.39, Kind::Red},
    };

    for (const Mark& m : marks) {
        switch (m.kind) {
        case Kind::Star: {
            // The brightest texel within 0.3 degrees: bright, and at least twice the mirror image's
            const SkyPatch here = measureSky(image, m.l, m.b, 0.3), mirror = measureSky(image, -m.l, m.b, 0.3);
            std::printf("  %s: brightest %.0f, at the mirror image %.0f\n", m.name, here.brightest, mirror.brightest);
            CHECK(here.brightest > 60.0, "%s's brightest texel is only %.0f of 255", m.name, here.brightest);
            CHECK(here.brightest >= 2.0 * mirror.brightest, "%s is %.0f, its mirror image %.0f", m.name,
                  here.brightest, mirror.brightest);
            break;
        }
        case Kind::Cloud: {
            // The average over a degree: at least twice the mirror image's
            const SkyPatch here = measureSky(image, m.l, m.b, 1.0), mirror = measureSky(image, -m.l, m.b, 1.0);
            std::printf("  %s: average %.1f, at the mirror image %.1f\n", m.name, here.mean, mirror.mean);
            CHECK(here.mean >= 2.0 * mirror.mean, "%s averages %.1f, its mirror image %.1f", m.name, here.mean,
                  mirror.mean);
            break;
        }
        case Kind::Red: {
            // Redder than the mirror image: the H-alpha glow
            const SkyPatch here = measureSky(image, m.l, m.b, 0.5), mirror = measureSky(image, -m.l, m.b, 0.5);
            std::printf("  %s: redness %.1f, at the mirror image %.1f\n", m.name, here.redness, mirror.redness);
            CHECK(here.redness > mirror.redness, "%s's redness is %.1f, its mirror image's %.1f", m.name,
                  here.redness, mirror.redness);
            break;
        }
        }
    }
}

void testCameraKeepOut() {
    // Where the eye is: distance behind the target, along forward
    auto eyeOf = [](const Camera& c) { return c.target + c.eyeOffset(); };

    // A ball on the line of sight, 1 AU in front of the target, 0.5 AU in radius. From 3 AU away
    // the eye is outside it, so nothing moves
    Camera camera = makeCamera(37.0, 60.0);
    const Vector3D target = camera.target;
    const Vector3D center = target - camera.forwardAxis() * 1.0;
    CHECK(!camera.keepOutside(center, 0.5) && camera.distance == 3.0, "an eye outside the ball was moved");

    // Zoomed in to 1.2 AU, the eye is 0.2 AU from the ball's center, inside it. It goes back to
    // 1.5 AU, on the ball's surface on the side it came from, still looking at the same target
    camera.distance = 1.2;
    CHECK(camera.keepOutside(center, 0.5), "an eye inside the ball wasn't moved");
    CHECK(std::abs(camera.distance - 1.5) < 1e-12, "the eye went back to %.15f AU, expected 1.5", camera.distance);
    CHECK(std::abs((eyeOf(camera) - center).magnitude() - 0.5) < 1e-12, "the eye ended %.15f AU from the center",
          (eyeOf(camera) - center).magnitude());
    CHECK(same(camera.target, target), "keeping out moved the target");
    CHECK(!camera.keepOutside(center, 0.5), "on the surface the eye was moved again");

    // A ball 1 AU off the line of sight is missed, however close the eye is
    camera.distance = 1.2;
    CHECK(!camera.keepOutside(center + camera.rightAxis() * 1.0, 0.5) && camera.distance == 1.2,
          "a ball beside the line of sight moved the eye");

    // Following a body puts its center at the target. Zoomed in past its reach, the eye goes back to it
    camera.distance = 0.1;
    CHECK(camera.keepOutside(target, 0.4), "an eye inside the followed body wasn't moved");
    CHECK(std::abs(camera.distance - 0.4) < 1e-12, "the eye went back to %.15f AU, expected 0.4", camera.distance);

    // Earth in the galaxy view after 10,000 years, 520,000 AU out: 1.15 of its radius still lands
    // right, though the radius is 10^-10 of the coordinates
    const double earthReach = 1.15 * 6371.0 / units::KM_PER_AU;
    Camera far = makeCamera(-120.0, 25.0);
    far.target = Vector3D(3.1e5, -4.2e5, 1.0e3);
    far.distance = 0.3 * earthReach;
    CHECK(far.keepOutside(far.target, earthReach), "an eye inside Earth, far out, wasn't moved");
    const double ended = (eyeOf(far) - far.target).magnitude();
    std::printf("  far out, the eye ended %.3e of Earth's reach off its surface\n", relative(ended, earthReach));
    CHECK(relative(ended, earthReach) < 1e-4, "far out, the eye ended %.6e AU from Earth's center, expected %.6e",
          ended, earthReach);
}

void testGalaxyClick() {
    // In the galaxy view a click lands on the ecliptic, tilted in the picture, and is turned back
    // into the simulation's coordinates for the new body
    SceneFrame frame;
    frame.galactic = true;
    frame.velocity = galaxy::sunVelocityKms().normalized() * (247.0 * units::KMS_TO_AU_PER_DAY);

    // Into the picture and back gives the same point: now, a year on, and 10,000 years on, when
    // the Sun has carried everything about 520,000 AU
    const double times[] = {0.0, 365.25, 3.6525e6};
    const Vector3D points[] = {{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {-5.2, 3.1, 0.4}, {30.0, -12.0, -2.5}};
    double worstPlace = 0.0;
    for (const double t : times) {
        for (const Vector3D& p : points) {
            const Vector3D q = frame.place(p, t);
            const double error = (frame.unplace(q, t) - p).magnitude() / std::max(1.0, q.magnitude());
            worstPlace = std::max(worstPlace, error);
            CHECK(error < 1e-14, "at day %.0f, point %+.1f, %+.1f, %+.1f came back %.2e off", t, p.x, p.y, p.z, error);
        }
    }
    const Vector3D d = Vector3D(0.3, -0.8, 0.52).normalized();
    const double turned = (frame.undirection(frame.direction(d)) - d).magnitude();
    CHECK(turned < 1e-14, "a direction turned into the picture and back is %.2e off", turned);
    std::printf("  into the picture and back: worst %.2e of the distance, directions %.2e\n", worstPlace, turned);

    // Points on the ecliptic through the target, drawn and clicked again, come back to the same
    // place, and back in the simulation they keep the target's z
    frame.now = 1e5;  // 274 years on, 14,000 AU from the start
    const Vector3D normal = frame.direction(Vector3D(0.0, 0.0, 1.0));
    const Vector3D across = frame.direction(Vector3D(1.0, 0.0, 0.0));
    const Vector3D along = frame.direction(Vector3D(0.0, 1.0, 0.0));
    const Vector3D simTarget(0.3, -0.2, 0.01);
    const double yaws[] = {0.0, 37.0, -120.0, 179.0};
    const double pitches[] = {90.0, 60.0, 25.0, 10.0, -40.0};
    const double offsets[][2] = {{0.0, 0.0}, {0.7, 0.2}, {-0.5, 0.9}, {0.3, -1.0}, {-1.0, -0.6}};
    double worst = 0.0, worstZ = 0.0;
    int count = 0, edgeOn = 0;
    for (const double yaw : yaws) {
        for (const double pitch : pitches) {
            Camera camera = makeCamera(yaw, pitch);
            camera.target = frame.place(simTarget);
            // Seen nearly edge-on, a pixel covers a long stretch of the plane: skip those views
            if (std::abs(normal.dot(camera.forwardAxis())) < 0.2) {
                ++edgeOn;
                continue;
            }
            for (const auto& o : offsets) {
                const Vector3D p = camera.target + across * o[0] + along * o[1];
                const std::optional<sf::Vector2f> s = camera.toScreen(p);
                CHECK(s.has_value(), "yaw %.0f, pitch %.0f: ecliptic point %+.1f, %+.1f is behind the eye", yaw,
                      pitch, o[0], o[1]);
                if (!s) continue;
                const std::optional<Vector3D> q = camera.pick(*s, camera.target, normal);
                CHECK(q.has_value(), "yaw %.0f, pitch %.0f: picking missed ecliptic point %+.1f, %+.1f", yaw, pitch,
                      o[0], o[1]);
                if (!q) continue;
                const double error = (*q - p).magnitude() / camera.distance;
                const double offPlane = std::abs(frame.unplace(*q).z - simTarget.z) / camera.distance;
                worst = std::max(worst, error);
                worstZ = std::max(worstZ, offPlane);
                ++count;
                CHECK(error < 1e-5, "yaw %.0f, pitch %.0f: ecliptic point %+.1f, %+.1f came back %.2e distances away",
                      yaw, pitch, o[0], o[1], error);
                CHECK(offPlane < 1e-5, "yaw %.0f, pitch %.0f: the click is %.2e distances off the ecliptic", yaw,
                      pitch, offPlane);
            }
        }
    }
    std::printf("  %d ecliptic points (%d edge-on views skipped), worst round trip %.2e, worst off the plane %.2e\n",
                count, edgeOn, worst, worstZ);

    // On the grid's own plane, the new pick agrees with the grid's
    const Camera flat = makeCamera(37.0, 60.0);
    for (const auto& o : offsets) {
        const sf::Vector2f s = pixel(flat, 300.0 * o[0], 300.0 * o[1]);
        const std::optional<Vector3D> a = flat.pick(s), b = flat.pick(s, flat.target, Vector3D(0.0, 0.0, 1.0));
        CHECK(a.has_value() == b.has_value(), "the grid's pick and the new pick disagree on a hit");
        if (a && b)
            CHECK((*a - *b).magnitude() <= 1e-15 * flat.distance, "the two picks are %.2e AU apart",
                  (*a - *b).magnitude());
    }
}

struct Test {
    const char* name;
    void (*run)();
};

const Test TESTS[] = {
    {"camera_round_trip", testCameraRoundTrip},
    {"camera_clip", testCameraClip},
    {"camera_zoom", testCameraZoom},
    {"camera_pan", testCameraPan},
    {"camera_pick_misses", testCameraPickMisses},
    {"camera_fit", testCameraFit},
    {"camera_galactic_scale", testCameraGalacticScale},
    {"sun_path", testSunPath},
    {"sheet_clocks", testSheetClocks},
    {"sheet_ball", testSheetBall},
    {"sheet_falling", testSheetFalling},
    {"sheet_center_clock", testSheetCenterClock},
    {"galaxy_click", testGalaxyClick},
    {"camera_keep_out", testCameraKeepOut},
    {"sky_orientation", testSkyOrientation},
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
