#include "Renderer.hpp"
#include "BlackHoleShader.hpp"
#include "GalaxySkyShader.hpp"
#include "SkyShader.hpp"
#include "SpacetimeSheet.hpp"
#include "SurfaceShader.hpp"
#include "emma/BlackHole.hpp"
#include "emma/Galaxy.hpp"
#include "emma/GalaxyModel.hpp"
#include "emma/Kerr.hpp"
#include "emma/KerrRay.hpp"
#include "emma/NeutronStar.hpp"
#include "emma/Quasar.hpp"
#include "emma/Spin.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <numeric>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

using namespace emma;

namespace {

// The sky, in the textures folder
constexpr const char* SKY_FILE = "sky.jpg";              // the whole sky from the Sun, used if the rest are missing
constexpr const char* FAR_SKY_FILE = "sky_far.jpg";      // the sky without the stars within 100 pc
constexpr const char* NEAR_STARS_FILE = "near_stars.csv";  // those stars, painted back from where the camera is
constexpr const char* STAR_LOOK_FILE = "star_look.csv";  // how the image drew stars of each magnitude
constexpr const char* FACE_FILE = "milky_way_face_on.jpg";  // ESA's face-on Milky Way (GalaxyModel.hpp)
constexpr int FACE_CPU_SIZE = 1024;       // texels across the CPU's copy: 39 pc each, plenty for calibrating
constexpr float GALAXY_VIEW_SHRINK = 2.f;  // the Milky Way on the screen is drawn at this fraction, then stretched
constexpr double STAR_SKIP_AU = 2000.0;   // a star closer than this to the camera is a body, or nearly
constexpr double FAINTEST_STAR = 13.0;    // fainter stars aren't painted: the image's own limit
constexpr double BAKE_SHIFT = 1e-3;       // paint again once the nearest star would move this many radians
constexpr float BAKE_EVERY = 0.25f;       // seconds: at most this often while the camera moves
constexpr double LOOK_WIDTH = 8192.0;     // texels across the map star_look.csv was measured on
constexpr unsigned SPOT_SIZE = 64;        // px, the soft spot drawn for each star
constexpr double SPOT_SIGMAS = 5.0;       // the spot reaches this many of its widths out, where it's dark
constexpr double GAMMA = 2.2;             // light to screen values, as the sky image was made with

// The Milky Way from the model, painted where the far image fades (stage 3 of the sky by place)
constexpr unsigned MODEL_W = 1024, MODEL_H = 512;  // texels: the model is smooth, so a small map does
constexpr double MODEL_MOVE = 0.05;      // paint again once the camera moves this share of its distance to the center
constexpr double MODEL_NEAR_CENTER_PC = 1e-3;  // added to that distance, so it never asks for less than this
constexpr double MODEL_REACH_PC = 1e5;   // farther than this from the center, the Galaxy is under a texel: black
constexpr int EXPOSURE_RAYS = 256;       // directions the exposure is worked out from
constexpr int CALIBRATE_BAND_DEG = 20;   // the band the model is matched to the photo in, |b| up to this
constexpr int CALIBRATE_STEP_DEG = 2;
constexpr int CALIBRATE_BOX = 4;         // texels each side of a sample the photo is averaged over

constexpr int GRID_LINES = 20;     // grid lines on each side of the middle
const sf::Color GRID_COLOR(120, 126, 165);
constexpr int SHEET_PIECES = 4;    // pieces per cell when the grid bends, so it curves smoothly
constexpr double SHEET_SMOOTHING = 0.75;  // smallest well width, in grid cells
constexpr double SHEET_EASE = 0.15;       // how quickly the depth adjusts, per frame

// Black holes
constexpr float HOLE_MARKER = 6.4f;        // px, the shadow's size when the hole is far away
constexpr double TRACE_FROM_PX = 1.0;      // start ray tracing once the shadow is this many px
constexpr float SETTLE_SECONDS = 0.25f;    // switch to full resolution after the view is still this long

// Neutron stars, up close. The tilt and the caps' size are drawing choices: real pulsars have
// all sorts of tilts, and the caps are drawn big enough to see
constexpr double NEUTRON_TRACE_FROM_PX = 3.0;     // ray trace once the star looks this many px in radius
constexpr double MAGNETIC_TILT = 45.0 * units::DEG;  // between the magnetic and spin axes
constexpr double CAP_RADIUS = 15.0 * units::DEG;     // a hot cap's angular radius

// The field lines and beams, a diagram. All drawing
// choices: the open field lines of a real pulsar start well under 1 degree from its poles.
// The drawn lines leave the surface at these angles from the magnetic axis, in degrees
constexpr double FIELD_LINE_FEET[4] = {25.0, 35.0, 45.0, 60.0};
constexpr double BEAM_HALF_WIDTH = 1.5 * units::DEG;  // the beams are 3 degrees across
constexpr double BEAM_RADII = 20.0;                   // and this many star radii long

// A quasar's jet is drawn this far out from the hole, in Rs. A drawing choice: the real jet runs on
// much farther
constexpr double JET_LENGTH_RS = 60.0;
// The jet as a beam from farther out: how many factors of ten its brightness covers on screen, from the
// brightest a jet can look (head-on) down to nothing. A drawing choice, like the spinning hole's disk
constexpr double JET_BEAM_DECADES = 6.0;
const sf::Color JET_BEAM_COLOR(140, 178, 255);  // bluish, like the shader's JET_COLOR and 3C 273's optical jet
// The beam is a cone: how fast it widens, as the tangent of its half-angle, for the glow and the core.
// Drawing choices, wider than the real jet so it reads as a beam; widths are real lengths, so the end
// coming toward you looks wider
constexpr double JET_BEAM_GLOW_SPREAD = 0.035;  // about 2 degrees
constexpr double JET_BEAM_CORE_SPREAD = 0.009;  // about 0.5 degrees
constexpr float JET_BEAM_GLOW_MIN_PX = 8.f;      // at the hole, where the cone has no width yet
constexpr float JET_BEAM_CORE_MIN_PX = 2.5f;
constexpr int JET_BEAM_PIECES = 32;              // straight pieces per side, so the width follows perspective
// The quasar's own light round the hole when it isn't ray traced, in px: the disk outshines everything there
constexpr float QUASAR_GLOW_CORE_PX = 9.f;
constexpr float QUASAR_GLOW_HALO_PX = 34.f;

// A spinning hole's disk reaches out to here, in GM/c^2: the shader's KERR_DISK_OUT
constexpr double KERR_DISK_OUT = 28.0;
// Miller's planet's radius in a traced picture, in px from wherever the camera is, like a marker.
// Thorne gives no size, and a real planet would be far under a pixel
constexpr double ORBITER_PX = 3.0;

// Real surfaces
constexpr double SURFACE_FROM_PX = 3.0;    // show the real surface once a body is this many px
constexpr float SATURN_RING_IN = 1.2388f;  // ring edges, in Saturn radii
constexpr float SATURN_RING_OUT = 2.2695f;
constexpr float MOON_RELIEF = 0.0115f;     // the Moon's 20 km of height range, in Moon radii

// The color of hot gas around a black hole, from dim red to near white
sf::Color holeColor(double g, std::uint8_t alpha = 255) {
    g = std::max(0.0, g);
    double r, gr, b;
    if (g <= 1.0) {
        r = 110.0 + 145.0 * g;
        gr = 35.0 + 125.0 * g;
        b = 12.0 + 48.0 * g;
    } else {
        const double k = std::min(1.0, (g - 1.0) / 0.6);
        r = 255.0;
        gr = 160.0 + 76.0 * k;
        b = 60.0 + 140.0 * k;
    }
    return sf::Color(static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(gr), static_cast<std::uint8_t>(b), alpha);
}

sf::Glsl::Vec3 glsl(const Vector3D& v) {
    return sf::Glsl::Vec3(static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z));
}

sf::Color toColor(Rgb c, std::uint8_t alpha = 255) {
    return sf::Color(c.r, c.g, c.b, alpha);
}

void drawDisc(sf::RenderTarget& target, sf::Vector2f at, float radius, sf::Color fill) {
    const std::size_t points = static_cast<std::size_t>(std::clamp(radius * 0.5f, 16.f, 256.f));
    sf::CircleShape disc(radius, points);
    disc.setOrigin(sf::Vector2f(radius, radius));
    disc.setPosition(at);
    disc.setFillColor(fill);
    target.draw(disc);
}

// The image at half the width and height, each pixel the average of four
sf::Image halved(const sf::Image& image) {
    const sf::Vector2u size = image.getSize();
    const unsigned w = std::max(1u, size.x / 2), h = std::max(1u, size.y / 2);
    const std::uint8_t* in = image.getPixelsPtr();
    std::vector<std::uint8_t> out(static_cast<std::size_t>(w) * h * 4);
    for (unsigned y = 0; y < h; ++y)
        for (unsigned x = 0; x < w; ++x)
            for (unsigned c = 0; c < 4; ++c) {
                unsigned sum = 0;
                for (unsigned dy = 0; dy < 2; ++dy)
                    for (unsigned dx = 0; dx < 2; ++dx) {
                        const unsigned sx = std::min(2 * x + dx, size.x - 1), sy = std::min(2 * y + dy, size.y - 1);
                        sum += in[(static_cast<std::size_t>(sy) * size.x + sx) * 4 + c];
                    }
                out[(static_cast<std::size_t>(y) * w + x) * 4 + c] = static_cast<std::uint8_t>((sum + 2) / 4);
            }
    return sf::Image(sf::Vector2u(w, h), out.data());
}

// A CSV file of numbers, without its first line, the column names. A row that isn't all
// numbers is skipped
std::vector<std::vector<double>> readNumbers(const std::filesystem::path& path) {
    std::vector<std::vector<double>> rows;
    std::ifstream in(path);
    std::string line;
    if (!std::getline(in, line)) return rows;
    while (std::getline(in, line)) {
        std::vector<double> row;
        std::stringstream fields(line);
        std::string field;
        bool ok = true;
        while (ok && std::getline(fields, field, ',')) {
            try {
                row.push_back(std::stod(field));
            } catch (...) {
                ok = false;
            }
        }
        if (ok && !row.empty()) rows.push_back(std::move(row));
    }
    return rows;
}

// Rounds up to a tidy number: 1, 2 or 5 times a power of ten
double niceStep(double raw) {
    const double decade = std::pow(10.0, std::floor(std::log10(raw)));
    for (const double m : {1.0, 2.0, 5.0})
        if (m * decade >= raw) return m * decade;
    return 10.0 * decade;
}

}

std::optional<std::filesystem::path> Renderer::findTexture(const std::string& file) const {
    namespace fs = std::filesystem;
    for (const fs::path& path : {fs::path("textures") / file, assetFolder / "textures" / file}) {
        std::error_code ec;
        if (fs::exists(path, ec)) return path;
    }
    return std::nullopt;
}

bool Renderer::prepareSky() {
    if (skyState != TraceState::Untried) return skyState == TraceState::Ready;
    skyState = TraceState::Failed;

    // A black map first, so the ray tracer always has something to read
    sf::Texture black;
    if (black.loadFromImage(sf::Image(sf::Vector2u(1u, 1u), sf::Color::Black))) skyMap = std::move(black);

    // The sky without the near stars, which are painted back from where the camera is. Without
    // their files, the whole sky image, as seen from the Sun wherever the camera is
    const auto farPath = findTexture(FAR_SKY_FILE), nearPath = findTexture(NEAR_STARS_FILE),
               lookPath = findTexture(STAR_LOOK_FILE);
    const bool withStars = farPath && nearPath && lookPath;
    const auto imagePath = withStars ? farPath : findTexture(SKY_FILE);
    sf::Image image;
    if (imagePath && image.loadFromFile(*imagePath)) {
        // A graphics card that can't hold a texture 8192 wide gets it at half size, or less
        while (image.getSize().x > sf::Texture::getMaximumSize()) image = halved(image);
        sf::Texture texture;
        if (texture.loadFromImage(image)) farSky = std::move(texture);
    }
    if (!farSky || !bakedSky.resize(farSky->getSize())) return false;
    bakedSky.setSmooth(true);
    bakedSky.setRepeated(true);  // longitude wraps around
    bakeReady = true;

    // The model's Milky Way, painted where the far image fades, its light scaled to the photo's
    if (sf::Shader::isAvailable() && galaxyShader.loadFromMemory(GALAXY_SKY_SHADER, sf::Shader::Type::Fragment) &&
        modelSky.resize(sf::Vector2u(MODEL_W, MODEL_H))) {
        modelSky.setSmooth(true);
        modelSky.setRepeated(true);
        faceReady = loadFace();
        calibrateModel(image);
        modelReady = galaxyScale > 0.0 && photoMean > 0.0;
    }

    if (withStars) {
        // near_stars.csv: hip, x, y, z (pc), absolute V, r, g, b. star_look.csv: V, light, peak
        for (const std::vector<double>& row : readNumbers(*nearPath)) {
            if (row.size() < 8) continue;
            NearStar s;
            s.hip = static_cast<int>(row[0]);
            s.pc = Vector3D(row[1], row[2], row[3]);
            s.absMag = row[4];
            s.r = static_cast<float>(row[5]);
            s.g = static_cast<float>(row[6]);
            s.b = static_cast<float>(row[7]);
            nearStars.push_back(s);
        }
        for (const std::vector<double>& row : readNumbers(*lookPath))
            if (row.size() >= 3 && row[1] > 0.0 && row[2] > 0.0) starLook.push_back(StarLook{row[0], row[1], row[2]});
        std::sort(starLook.begin(), starLook.end(), [](const StarLook& a, const StarLook& b) { return a.v < b.v; });
        if (starLook.empty()) nearStars.clear();
    }

    // One star's soft spot: a bell curve, already put through the screen's curve the way the image
    // is, reaching SPOT_SIGMAS of its widths out to each edge, where it's dark
    std::vector<std::uint8_t> spot(static_cast<std::size_t>(SPOT_SIZE) * SPOT_SIZE * 4);
    const double sigma = SPOT_SIZE / (2.0 * SPOT_SIGMAS);
    for (unsigned y = 0; y < SPOT_SIZE; ++y)
        for (unsigned x = 0; x < SPOT_SIZE; ++x) {
            const double dx = x + 0.5 - 0.5 * SPOT_SIZE, dy = y + 0.5 - 0.5 * SPOT_SIZE;
            const double light = std::exp(-(dx * dx + dy * dy) / (2.0 * sigma * sigma));
            const auto v = static_cast<std::uint8_t>(255.0 * std::pow(light, 1.0 / GAMMA) + 0.5);
            std::uint8_t* p = &spot[(static_cast<std::size_t>(y) * SPOT_SIZE + x) * 4];
            p[0] = p[1] = p[2] = v;
            p[3] = 255;
        }
    if (!starSpot.loadFromImage(sf::Image(sf::Vector2u(SPOT_SIZE, SPOT_SIZE), spot.data()))) nearStars.clear();
    starSpot.setSmooth(true);

    if (sf::Shader::isAvailable() && skyShader.loadFromMemory(SKY_SHADER, sf::Shader::Type::Fragment))
        skyState = TraceState::Ready;
    return skyState == TraceState::Ready;
}

const sf::Texture& Renderer::skyTexture() const {
    return bakedOnce ? bakedSky.getTexture() : *skyMap;
}

Renderer::StarLook Renderer::lookFor(double magnitude) const {
    // Between two rows, straight lines in the log of light and peak; past the ends, the end rows
    if (magnitude <= starLook.front().v) return starLook.front();
    if (magnitude >= starLook.back().v) return starLook.back();
    std::size_t k = 1;
    while (starLook[k].v < magnitude) ++k;
    const StarLook& a = starLook[k - 1];
    const StarLook& b = starLook[k];
    const double t = (magnitude - a.v) / (b.v - a.v);
    return StarLook{magnitude, a.light * std::pow(b.light / a.light, t), a.peak * std::pow(b.peak / a.peak, t)};
}

void Renderer::calibrateModel(const sf::Image& image) {
    const sf::Vector2u size = image.getSize();
    const std::uint8_t* px = image.getPixelsPtr();
    if (size.x == 0 || size.y == 0) return;
    auto texelLight = [&](unsigned i, unsigned j) {
        const std::uint8_t* p = px + (static_cast<std::size_t>(j) * size.x + i) * 4;
        return (std::pow(p[0] / 255.0, GAMMA) + std::pow(p[1] / 255.0, GAMMA) + std::pow(p[2] / 255.0, GAMMA)) / 3.0;
    };

    // The photographed sky's mean light over the whole sky, each row weighted by the sky it covers
    double sum = 0.0, weight = 0.0;
    for (unsigned j = 0; j < size.y; j += 8) {
        const double w = std::cos((0.5 - (j + 0.5) / size.y) * units::PI);
        for (unsigned i = 0; i < size.x; i += 8) {
            sum += w * texelLight(i, j);
            weight += w;
        }
    }
    photoMean = weight > 0.0 ? sum / weight : 0.0;

    // The scale: the median, along the band seen from the Sun, of the photo's light over the model's. The
    // image's first row is the north, its middle column the Galactic center
    std::vector<double> ratios;
    for (int b = -CALIBRATE_BAND_DEG; b <= CALIBRATE_BAND_DEG; b += CALIBRATE_STEP_DEG)
        for (int l = -180; l < 180; l += CALIBRATE_STEP_DEG) {
            const double lon = l * units::DEG, lat = b * units::DEG;
            const Vector3D dir(std::cos(lat) * std::cos(lon), std::cos(lat) * std::sin(lon), std::sin(lat));
            const double model =
                galaxymodel::skyLight(Vector3D(), dir, galaxymodel::defaultCenterPc(), faceReady ? &faceMap : nullptr)
                    .mean();
            if (model <= 0.0) continue;
            const int ci = static_cast<int>((lon / (2.0 * units::PI) + 0.5) * size.x);
            const int cj = static_cast<int>((0.5 - lat / units::PI) * size.y);
            double photo = 0.0;
            int count = 0;
            for (int dj = -CALIBRATE_BOX; dj <= CALIBRATE_BOX; ++dj)
                for (int di = -CALIBRATE_BOX; di <= CALIBRATE_BOX; ++di) {
                    const int j = std::clamp(cj + dj, 0, static_cast<int>(size.y) - 1);
                    const int i = ((ci + di) % static_cast<int>(size.x) + static_cast<int>(size.x)) % static_cast<int>(size.x);
                    photo += texelLight(static_cast<unsigned>(i), static_cast<unsigned>(j));
                    ++count;
                }
            ratios.push_back(photo / count / model);
        }
    if (ratios.empty()) return;
    std::nth_element(ratios.begin(), ratios.begin() + static_cast<std::ptrdiff_t>(ratios.size() / 2), ratios.end());
    galaxyScale = ratios[ratios.size() / 2];
}

bool Renderer::loadFace() {
    const auto path = findTexture(FACE_FILE);
    sf::Image image;
    if (!path || !image.loadFromFile(*path)) return false;
    while (image.getSize().x > sf::Texture::getMaximumSize()) image = halved(image);
    const sf::Vector2u size = image.getSize();
    if (size.x != size.y || size.x < static_cast<unsigned>(FACE_CPU_SIZE) || !faceTexture.loadFromImage(image))
        return false;
    faceTexture.setSmooth(true);  // no mipmaps: the shader reads it inside a loop, where they'd be undefined

    // The CPU's copy: each texel the mean of a block of the picture's, in linear light
    const std::uint8_t* px = image.getPixelsPtr();
    const unsigned block = size.x / FACE_CPU_SIZE;
    std::vector<double> toLight(256);
    for (int v = 0; v < 256; ++v) toLight[static_cast<std::size_t>(v)] = std::pow(v / 255.0, GAMMA);
    faceMap.size = FACE_CPU_SIZE;
    faceMap.light.assign(static_cast<std::size_t>(FACE_CPU_SIZE) * FACE_CPU_SIZE * 3, 0.f);
    for (unsigned j = 0; j < static_cast<unsigned>(FACE_CPU_SIZE); ++j)
        for (unsigned i = 0; i < static_cast<unsigned>(FACE_CPU_SIZE); ++i)
            for (unsigned c = 0; c < 3; ++c) {
                double sum = 0.0;
                for (unsigned dj = 0; dj < block; ++dj)
                    for (unsigned di = 0; di < block; ++di)
                        sum += toLight[px[((static_cast<std::size_t>(j) * block + dj) * size.x + i * block + di) * 4 + c]];
                faceMap.light[(static_cast<std::size_t>(j) * FACE_CPU_SIZE + i) * 3 + c] =
                    static_cast<float>(sum / (block * block));
            }
    galaxymodel::normalizeFace(faceMap);
    return faceMap.perUnit > 0.0;
}

void Renderer::setGalaxyUniforms(const Vector3D& fromCenter) {
    using namespace galaxymodel;
    galaxyShader.setUniform("uFromCenter", glsl(fromCenter));
    galaxyShader.setUniform("uScale", static_cast<float>(galaxyScale * modelExposure));
    galaxyShader.setUniform("uNsc", sf::Glsl::Vec4(static_cast<float>(sersicRho0(NSC_MASS, NSC_RE, NSC_N, NSC_Q)),
                                                    static_cast<float>(NSC_RE), static_cast<float>(sersicB(NSC_N)),
                                                    static_cast<float>(sersicP(NSC_N))));
    galaxyShader.setUniform("uDustPerGas", static_cast<float>(HYDROGEN_PER_CM3 * PARSEC_CM * AV_PER_HYDROGEN));
    galaxyShader.setUniform("uFacePerUnit", static_cast<float>(faceReady ? faceMap.perUnit : 0.0));
    galaxyShader.setUniform("uFaceAcross", static_cast<float>(FACE_PC_ACROSS));
    if (faceReady) galaxyShader.setUniform("uFace", faceTexture);
}

bool Renderer::bakeModel(const Vector3D& observerPc, const Vector3D& centerPc) {
    modelFrom = observerPc;
    modelCenter = centerPc;
    modelOnce = true;
    const Vector3D fromCenter = observerPc - centerPc;
    if (fromCenter.magnitude() > MODEL_REACH_PC) {
        modelSky.clear(sf::Color::Black);
        modelSky.display();
        modelExposure = 1.0;
        return true;
    }

    // The exposure, like an eye's: never brighter than the photo, but turned down where the sky as a
    // whole is brighter than ours, so its shape still shows. A drawing choice
    double mean = 0.0;
    for (int k = 0; k < EXPOSURE_RAYS; ++k) {
        const double z = 1.0 - 2.0 * (k + 0.5) / EXPOSURE_RAYS, across = std::sqrt(std::max(0.0, 1.0 - z * z));
        const double phi = 2.399963229728653 * k;  // the golden angle, so the rays spread evenly
        mean += galaxymodel::skyLight(observerPc, Vector3D(across * std::cos(phi), across * std::sin(phi), z), centerPc,
                                      faceReady ? &faceMap : nullptr)
                    .mean();
    }
    mean /= EXPOSURE_RAYS;
    const double lit = galaxyScale * mean;
    modelExposure = lit > photoMean ? photoMean / lit : 1.0;

    galaxyShader.setUniform("uMode", 0);
    galaxyShader.setUniform("uSize", sf::Glsl::Vec2(static_cast<float>(MODEL_W), static_cast<float>(MODEL_H)));
    setGalaxyUniforms(fromCenter);

    const float w = static_cast<float>(MODEL_W), h = static_cast<float>(MODEL_H);
    sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
    quad[0].position = sf::Vector2f(0.f, 0.f);
    quad[1].position = sf::Vector2f(w, 0.f);
    quad[2].position = sf::Vector2f(0.f, h);
    quad[3].position = sf::Vector2f(w, h);
    sf::RenderStates states;
    states.shader = &galaxyShader;
    modelSky.clear(sf::Color::Black);
    modelSky.draw(quad, states);
    modelSky.display();
    return true;
}

void Renderer::bakeSky(const Vector3D& observerPc, const Vector3D& centerPc, bool sunIsBody) {
    // Paint again only when it would show: the far image's share changed, the camera moved far
    // enough to shift the nearest painted star by about a texel, or the model's Milky Way needs painting
    // again. A big jump, like a new scene, is painted at once; small moves at most every BAKE_EVERY seconds
    const double share = galaxy::skyImageShare(observerPc.magnitude());
    const double moved = (observerPc - bakedFrom).magnitude();
    const bool modelDue =
        modelReady && share < 1.0 &&
        (!modelOnce || (centerPc - modelCenter).magnitude() > 1e-6 ||
         (observerPc - modelFrom).magnitude() >
             MODEL_MOVE * ((observerPc - centerPc).magnitude() + MODEL_NEAR_CENTER_PC));
    const bool changed = !bakedOnce || sunIsBody != bakedSunIsBody || std::abs(share - bakedShare) > 0.005 ||
                         moved > BAKE_SHIFT * nearestPc || modelDue;
    if (!changed) return;
    if (bakedOnce && moved < nearestPc && sinceBake.getElapsedTime().asSeconds() < BAKE_EVERY) return;
    if (modelDue) bakeModel(observerPc, centerPc);

    const sf::Vector2u size = bakedSky.getSize();
    const float w = static_cast<float>(size.x), h = static_cast<float>(size.y);
    bakedSky.clear(sf::Color::Black);

    // The far image, upside down: in a texture painted this way the first row is the bottom of the
    // picture, and the shaders read the first row as the north, the top of an image file. With the
    // model it's drawn whole and the model laid over it; without, it fades to black
    const bool withModel = modelReady && modelOnce;
    if (share > 0.0) {
        sf::Sprite far(*farSky);
        const sf::Vector2u farSize = farSky->getSize();
        far.setScale(sf::Vector2f(w / static_cast<float>(farSize.x), -h / static_cast<float>(farSize.y)));
        far.setPosition(sf::Vector2f(0.f, h));
        const auto level = static_cast<std::uint8_t>(withModel ? 255 : 255.0 * share + 0.5);
        far.setColor(sf::Color(level, level, level));
        bakedSky.draw(far);
    }
    // The model's Milky Way, over the far image as much as the far image has faded. Both maps are painted
    // the same way up, so it's drawn as it is
    if (withModel && share < 1.0) {
        sf::Sprite model(modelSky.getTexture());
        model.setScale(sf::Vector2f(w / static_cast<float>(MODEL_W), h / static_cast<float>(MODEL_H)));
        model.setColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(255.0 * (1.0 - share) + 0.5)));
        bakedSky.draw(model);
    }

    // The near stars, each as a soft spot as wide and bright as the image drew stars that bright
    double nearest = std::numeric_limits<double>::infinity();
    if (!nearStars.empty()) {
        sf::VertexArray spots(sf::PrimitiveType::Triangles);
        const float spotPx = static_cast<float>(SPOT_SIZE);
        const double skipPc = STAR_SKIP_AU / units::AU_PER_PARSEC;
        const double texelScale = w / LOOK_WIDTH;
        auto encode = [](double light) {
            return static_cast<std::uint8_t>(255.0 * std::pow(std::clamp(light, 0.0, 1.0), 1.0 / GAMMA) + 0.5);
        };
        for (const NearStar& s : nearStars) {
            if (s.hip == 0 && sunIsBody) continue;
            const Vector3D d = s.pc - observerPc;
            const double pc = d.magnitude();
            if (pc < skipPc) continue;
            const double m = galaxy::apparentMagnitude(s.absMag, pc);
            if (m > FAINTEST_STAR) continue;
            nearest = std::min(nearest, pc);

            // Its width from its light and peak: a bell curve's light is 2 pi sigma^2 times its peak
            const StarLook look = lookFor(m);
            const double sigma = std::clamp(std::sqrt(look.light / (2.0 * units::PI * look.peak)), 0.5, 8.0) * texelScale;
            const Vector3D u = d / pc;
            const double lon = std::atan2(u.y, u.x), lat = std::asin(std::clamp(u.z, -1.0, 1.0));
            const float cx = static_cast<float>((lon / (2.0 * units::PI) + 0.5) * w);
            const float cy = static_cast<float>((0.5 + lat / units::PI) * h);  // the north at the bottom, see above
            const float hy = static_cast<float>(SPOT_SIGMAS * sigma);
            // The map is stretched across by 1 / cos(latitude), so the spot is too
            const float hx = std::min(static_cast<float>(SPOT_SIGMAS * sigma / std::max(std::cos(lat), 0.05)), 0.25f * w);
            const sf::Color c(encode(look.peak * s.r), encode(look.peak * s.g), encode(look.peak * s.b));
            auto add = [&](float x) {
                const sf::Vertex a{{x - hx, cy - hy}, c, {0.f, 0.f}}, b{{x + hx, cy - hy}, c, {spotPx, 0.f}},
                    e{{x + hx, cy + hy}, c, {spotPx, spotPx}}, f{{x - hx, cy + hy}, c, {0.f, spotPx}};
                for (const sf::Vertex& v : {a, b, e, a, e, f}) spots.append(v);
            };
            add(cx);
            // A spot across the map's left or right edge shows on the other side too
            if (cx - hx < 0.f) add(cx + w);
            if (cx + hx > w) add(cx - w);
        }
        sf::RenderStates states;
        states.blendMode = sf::BlendAdd;  // light adds up
        states.texture = &starSpot;
        bakedSky.draw(spots, states);
    }
    bakedSky.display();
    static_cast<void>(bakedSky.generateMipmap());  // smaller copies, so stars don't flicker

    nearestPc = std::isfinite(nearest) ? nearest : 1.0;
    bakedOnce = true;
    bakedFrom = observerPc;
    bakedShare = share;
    bakedSunIsBody = sunIsBody;
    sinceBake.restart();
}

void Renderer::drawStarfield(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                             float brightness, const Vector3D& observerPc, const Vector3D& centerPc,
                             bool sunIsBody) {
    skyBrightness = brightness;
    if (brightness <= 0.f || !prepareSky()) return;
    bakeSky(observerPc, centerPc, sunIsBody);

    // The shader works out each pixel's direction from the camera's axes, in Galactic coordinates
    // like the map. gl_FragCoord counts from the window's bottom left, so the middle is flipped
    sf::Shader& s = skyShader;
    const sf::Vector2f m = camera.middle();
    s.setUniform("uCenter", sf::Glsl::Vec2(m.x, static_cast<float>(target.getSize().y) - m.y));
    s.setUniform("uFocal", static_cast<float>(camera.focal()));
    s.setUniform("uRight", glsl(frame.toGalactic(camera.rightAxis())));
    s.setUniform("uUp", glsl(frame.toGalactic(camera.upAxis())));
    s.setUniform("uForward", glsl(frame.toGalactic(camera.forwardAxis())));
    s.setUniform("uSky", skyTexture());
    s.setUniform("uBrightness", brightness);

    const sf::FloatRect& area = camera.viewport;
    sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
    quad[0].position = area.position;
    quad[1].position = area.position + sf::Vector2f(area.size.x, 0.f);
    quad[2].position = area.position + sf::Vector2f(0.f, area.size.y);
    quad[3].position = area.position + area.size;
    sf::RenderStates states;
    states.shader = &skyShader;
    target.draw(quad, states);

    drawGalaxyView(target, camera, frame, brightness, observerPc, centerPc);
}

void Renderer::drawGalaxyView(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                              float brightness, const Vector3D& observerPc, const Vector3D& centerPc) {
    const double share = galaxy::skyImageShare(observerPc.magnitude());
    const Vector3D fromCenter = observerPc - centerPc;
    if (!modelReady || !modelOnce || share >= 1.0 || fromCenter.magnitude() > MODEL_REACH_PC) return;

    const sf::FloatRect& area = camera.viewport;
    const sf::Vector2u size(std::max(1u, static_cast<unsigned>(area.size.x / GALAXY_VIEW_SHRINK)),
                            std::max(1u, static_cast<unsigned>(area.size.y / GALAXY_VIEW_SHRINK)));
    const Vector3D right = frame.toGalactic(camera.rightAxis()), up = frame.toGalactic(camera.upAxis()),
                   forward = frame.toGalactic(camera.forwardAxis());
    const double scale = galaxyScale * modelExposure, focal = camera.focal();
    const sf::Vector2f middle = camera.middle();

    // Drawn again only when something it depends on has changed
    const bool resized = galaxyView.getSize() != size;
    if (resized && !galaxyView.resize(size)) return;
    auto unchanged = [](const Vector3D& a, const Vector3D& b) { return a.x == b.x && a.y == b.y && a.z == b.z; };
    const bool same = galaxyViewOnce && !resized && unchanged(observerPc, viewFrom) && unchanged(right, viewRight) &&
                      unchanged(up, viewUp) && unchanged(forward, viewForward) && scale == viewScale &&
                      focal == viewFocal && middle == viewMiddle;
    if (!same) {
        // The view's middle in the smaller picture, counted from its bottom left like gl_FragCoord
        const float cx = (middle.x - area.position.x) / GALAXY_VIEW_SHRINK;
        const float cy = (area.size.y - (middle.y - area.position.y)) / GALAXY_VIEW_SHRINK;
        galaxyShader.setUniform("uMode", 1);
        galaxyShader.setUniform("uCenter", sf::Glsl::Vec2(cx, cy));
        galaxyShader.setUniform("uFocal", static_cast<float>(focal / GALAXY_VIEW_SHRINK));
        galaxyShader.setUniform("uRight", glsl(right));
        galaxyShader.setUniform("uUp", glsl(up));
        galaxyShader.setUniform("uForward", glsl(forward));
        setGalaxyUniforms(fromCenter);

        const float w = static_cast<float>(size.x), h = static_cast<float>(size.y);
        sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
        quad[0].position = sf::Vector2f(0.f, 0.f);
        quad[1].position = sf::Vector2f(w, 0.f);
        quad[2].position = sf::Vector2f(0.f, h);
        quad[3].position = sf::Vector2f(w, h);
        sf::RenderStates states;
        states.shader = &galaxyShader;
        galaxyView.clear(sf::Color::Black);
        galaxyView.draw(quad, states);
        galaxyView.display();
        galaxyView.setSmooth(true);
        galaxyViewOnce = true;
        viewFrom = observerPc;
        viewRight = right;
        viewUp = up;
        viewForward = forward;
        viewScale = scale;
        viewFocal = focal;
        viewMiddle = middle;
    }

    // Over the sky as much as the far image has faded, as bright as the Sky slider says
    sf::Sprite sprite(galaxyView.getTexture());
    sprite.setPosition(area.position);
    sprite.setScale(sf::Vector2f(GALAXY_VIEW_SHRINK, GALAXY_VIEW_SHRINK));
    const auto level = static_cast<std::uint8_t>(255.0 * std::clamp(static_cast<double>(brightness), 0.0, 1.0) + 0.5);
    sprite.setColor(sf::Color(level, level, level, static_cast<std::uint8_t>(255.0 * (1.0 - share) + 0.5)));
    target.draw(sprite);
}

void Renderer::addSegment(const Camera& camera, Vector3D a, Vector3D b, sf::Color ca, sf::Color cb) {
    if (!camera.clip(a, b)) return;
    lines.append(sf::Vertex{camera.project(a), ca});
    lines.append(sf::Vertex{camera.project(b), cb});
}

double Renderer::drawGrid(sf::RenderTarget& target, const Camera& camera, const std::vector<sheet::Mass>& masses,
                          double sheetDepth, double opacity) {
    // A square grid around the target. Its spacing follows the zoom, and it fades at the edges
    const double step = niceStep(camera.distance / 5.0);
    const Vector3D& t = camera.target;
    const double cx = std::round(t.x / step) * step, cy = std::round(t.y / step) * step;
    const double reach = GRID_LINES * step;
    auto shade = [&](double x, double y) {
        const double fade = std::max(0.0, 1.0 - std::hypot(x - cx, y - cy) / reach);
        return sf::Color(GRID_COLOR.r, GRID_COLOR.g, GRID_COLOR.b,
                         static_cast<std::uint8_t>(40.0 * fade * std::clamp(opacity, 0.0, 1.0)));
    };

    // psi at the middle of the view, using the bodies' real sizes
    const double here = sheet::depthAt(masses, t);

    // Cut every line into pieces so it can bend
    const int count = 2 * GRID_LINES + 1;
    const int points = 2 * GRID_LINES * SHEET_PIECES + 1;
    const double piece = step / SHEET_PIECES;
    auto at = [&](int family, int line, int point) {
        const double across = (line - GRID_LINES) * step, along = -reach + point * piece;
        return family == 0 ? Vector3D(cx + across, cy + along, t.z) : Vector3D(cx + along, cy + across, t.z);
    };

    // Bent grid: work out how deep each point dips, then scale it so the deepest dip is a
    // fixed share of the view. The sheet hangs below the bodies' plane
    const bool bend = sheetDepth > 0.0 && !masses.empty();
    sheetDips.assign(bend ? static_cast<std::size_t>(2 * count * points) : 0, 0.0);
    double top = 0.0;
    if (bend) {
        const double smoothing = SHEET_SMOOTHING * step;
        const sheet::FallingFrame falling = sheet::fallingAt(masses, t, smoothing);
        double low = std::numeric_limits<double>::infinity(), high = -low;
        for (int f = 0; f < 2; ++f)
            for (int k = 0; k < count; ++k)
                for (int j = 0; j < points; ++j) {
                    const double d = sheet::dip(masses, falling, at(f, k, j), smoothing);
                    sheetDips[static_cast<std::size_t>((f * count + k) * points + j)] = d;
                    low = std::min(low, d);
                    high = std::max(high, d);
                }
        top = low;  // the shallowest point sits on the plane
        // Change the scale gradually so the sheet doesn't jump (big changes happen at once)
        const double range = high - low;
        const double want = range > 0.0 ? sheetDepth * camera.distance / range : 0.0;
        if (sheetScale <= 0.0 || want <= 0.0 || want > 10.0 * sheetScale || want < 0.1 * sheetScale)
            sheetScale = want;
        else
            sheetScale += SHEET_EASE * (want - sheetScale);
    }
    auto bent = [&](int f, int k, int j) {
        Vector3D p = at(f, k, j);
        const std::size_t index = static_cast<std::size_t>((f * count + k) * points + j);
        if (bend) p.z -= sheetScale * (sheetDips[index] - top);
        return p;
    };

    lines.clear();
    for (int f = 0; f < 2; ++f) {
        for (int k = 0; k < count; ++k) {
            // A flat grid only needs the corners; a bent one needs every piece
            const int stride = bend ? 1 : SHEET_PIECES;
            for (int j = 0; j + stride < points; j += stride) {
                const Vector3D a = bent(f, k, j), b = bent(f, k, j + stride);
                addSegment(camera, camera.toCamera(a), camera.toCamera(b), shade(a.x, a.y), shade(b.x, b.y));
            }
        }
    }
    target.draw(lines);
    return here;
}

float Renderer::screenRadius(double mass, double radiusAU, double pxPerAU) {
    const double trueRadius = radiusAU * pxPerAU;
    const double marker = std::clamp(1.5 + 0.6 * (std::log10(std::max(mass, 1e-12)) + 10.0), 1.5, 9.0);
    return static_cast<float>(std::max(trueRadius, marker));
}

void Renderer::drawTrails(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                          const std::vector<Body>& bodies, int skip) {
    lines.clear();
    for (std::size_t index = 0; index < bodies.size(); ++index) {
        if (static_cast<int>(index) == skip) continue;
        const Body& b = bodies[index];
        const std::size_t n = b.trail.size();
        if (n == 0) continue;
        auto alpha = [n](std::size_t k) { return static_cast<std::uint8_t>(170 * k / n); };
        // Each point is drawn where it was when recorded (this matters in the galaxy view)
        auto at = [&](std::size_t i) {
            return i < n ? frame.place(b.trail[i].position, b.trail[i].time) : frame.place(b.position);
        };
        Vector3D prev = camera.toCamera(at(0));
        for (std::size_t i = 1; i <= n; ++i) {
            // the last piece connects the trail to the body
            const Vector3D cur = camera.toCamera(at(i));
            addSegment(camera, prev, cur, toColor(b.color, alpha(i - 1)), toColor(b.color, alpha(i)));
            prev = cur;
        }
    }
    target.draw(lines);
}

void Renderer::drawBodies(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                          const std::vector<Body>& bodies, double julianDay, int skip, int skipAlso) {
    const std::size_t n = bodies.size();
    screen.resize(n);
    radii.assign(n, 0.f);
    depth.resize(n);
    visible.assign(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        const Vector3D c = camera.toCamera(frame.place(bodies[i].position));
        depth[i] = c.z;
        const int index = static_cast<int>(i);
        if (!camera.inFront(c) || bodies[i].isBlackHole() || index == skip || index == skipAlso) continue;
        screen[i] = camera.project(c);
        radii[i] = screenRadius(bodies[i].mass, bodies[i].radius, camera.focal() / c.z);
        visible[i] = 1;
    }

    // Zoomed out, a moon sits inside its planet's marker; hide it until they separate
    order.resize(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(),
              [&bodies](std::size_t a, std::size_t b) { return bodies[a].mass > bodies[b].mass; });

    const sf::FloatRect& vp = camera.viewport;
    drawn.clear();
    for (std::size_t rank = 0; rank < n; ++rank) {
        const std::size_t i = order[rank];
        if (!visible[i]) continue;
        const sf::Vector2f p = screen[i];
        const float reach = radii[i] * 3.f;
        if (p.x + reach < vp.position.x || p.x - reach > vp.position.x + vp.size.x ||
            p.y + reach < vp.position.y || p.y - reach > vp.position.y + vp.size.y)
            continue;

        bool hidden = false;
        for (std::size_t k = 0; k < std::min<std::size_t>(rank, 32); ++k) {
            const std::size_t j = order[k];
            if (!visible[j]) continue;
            const float dx = screen[j].x - p.x, dy = screen[j].y - p.y;
            if (dx * dx + dy * dy < radii[j] * radii[j]) {
                hidden = true;
                break;
            }
        }
        if (!hidden) drawn.push_back(i);
    }

    // The Sun lights the planets' surfaces
    std::optional<Vector3D> sun;
    for (const Body& b : bodies)
        if (b.name == "Sun") sun = frame.place(b.position);

    // Farthest first, so nearer bodies land on top
    std::sort(drawn.begin(), drawn.end(), [this](std::size_t a, std::size_t b) { return depth[a] > depth[b]; });
    for (const std::size_t i : drawn) {
        const Body& b = bodies[i];
        const sf::Vector2f p = screen[i];
        const float r = radii[i];
        if (Body::classify(b.mass) == BodyClass::Star) {
            // a soft glow around stars
            drawDisc(target, p, r * 2.8f, toColor(b.color, 16));
            drawDisc(target, p, r * 1.9f, toColor(b.color, 36));
        }
        // Close enough: draw the real surface
        const double trueRadius = b.radius * camera.focal() / depth[i];
        const bool surface = trueRadius >= SURFACE_FROM_PX && trueRadius + 1e-3 >= r &&
                             drawSurface(target, camera, frame, b, p, static_cast<float>(trueRadius), sun, julianDay);
        if (!surface) drawDisc(target, p, r, toColor(b.color));
    }
}

void Renderer::drawFlashes(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                           const std::vector<MergeFlash>& flashes) const {
    for (const MergeFlash& f : flashes) {
        const std::optional<sf::Vector2f> at = camera.toScreen(frame.place(f.position));
        if (!at) continue;
        const float t = std::clamp(f.age / Simulation::FLASH_LIFETIME, 0.f, 1.f);
        const float r = 5.f + 30.f * t;
        sf::CircleShape ring(r, 48);
        ring.setOrigin(sf::Vector2f(r, r));
        ring.setPosition(*at);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.f);
        ring.setOutlineColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(255.f * (1.f - t))));
        target.draw(ring);
    }
}

void Renderer::drawRay(sf::RenderTarget& target, const Camera& camera, const Vector3D& from, const Vector3D& to,
                       sf::Color color) {
    constexpr int DASHES = 16;
    lines.clear();
    const Vector3D step = (to - from) / (2.0 * DASHES);
    for (int k = 0; k < 2 * DASHES; k += 2)
        addSegment(camera, camera.toCamera(from + step * k), camera.toCamera(from + step * (k + 1)), color, color);
    target.draw(lines);
}

void Renderer::drawPath(sf::RenderTarget& target, const Camera& camera, const std::vector<Vector3D>& path,
                        Rgb color) {
    if (path.size() < 2) return;
    // Every other piece, so the line is dashed. Long dashes mean the body moves fast
    lines.clear();
    const sf::Color c = toColor(color, 200);
    for (std::size_t i = 1; i < path.size(); i += 2)
        addSegment(camera, camera.toCamera(path[i - 1]), camera.toCamera(path[i]), c, c);
    target.draw(lines);
}

void Renderer::drawGhost(sf::RenderTarget& target, sf::Vector2f at, float radius, Rgb color) const {
    sf::CircleShape ghost(radius, 32);
    ghost.setOrigin(sf::Vector2f(radius, radius));
    ghost.setPosition(at);
    ghost.setFillColor(toColor(color, 70));
    ghost.setOutlineThickness(1.f);
    ghost.setOutlineColor(toColor(color, 200));
    target.draw(ghost);
}

void Renderer::drawArrow(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to, sf::Color color) const {
    const sf::Vector2f d = to - from;
    const float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 1.f) return;
    const sf::Vector2f u = d / len;
    const sf::Vector2f n(-u.y, u.x);
    const float head = std::min(10.f, len * 0.5f);
    const sf::Vector2f base = to - u * head;
    const float w = 1.f;  // half the shaft width

    const sf::Vertex shaft[] = {
        sf::Vertex{from + n * w, color}, sf::Vertex{base + n * w, color}, sf::Vertex{base - n * w, color},
        sf::Vertex{from + n * w, color}, sf::Vertex{base - n * w, color}, sf::Vertex{from - n * w, color},
    };
    target.draw(shaft, 6, sf::PrimitiveType::Triangles);

    const sf::Vertex tip[] = {
        sf::Vertex{to, color},
        sf::Vertex{base + n * (head * 0.45f), color},
        sf::Vertex{base - n * (head * 0.45f), color},
    };
    target.draw(tip, 3, sf::PrimitiveType::Triangles);
}

// ---------------------------------------------------------------------------- Real surfaces

std::optional<sf::Texture> Renderer::loadTexture(const std::string& file, bool wraps) {
    namespace fs = std::filesystem;
    for (const fs::path& path : {fs::path("textures") / file, assetFolder / "textures" / file}) {
        std::error_code ec;
        if (!fs::exists(path, ec)) continue;
        sf::Texture texture;
        if (!texture.loadFromFile(path)) continue;
        texture.setSmooth(true);
        if (wraps) {
            // Maps wrap around, and smaller copies stop distant planets from flickering
            texture.setRepeated(true);
            static_cast<void>(texture.generateMipmap());
        }
        return texture;
    }
    return std::nullopt;
}

const Renderer::Surface& Renderer::surfaceFor(const std::string& name) {
    Surface& maps = surfaces[name];
    if (!maps.tried) {
        maps.tried = true;
        std::string base = name;
        std::transform(base.begin(), base.end(), base.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        maps.color = loadTexture(base + ".jpg", true);
        maps.night = loadTexture(base + "_night.jpg", true);
        maps.clouds = loadTexture(base + "_clouds.jpg", true);
        maps.height = loadTexture(base + "_height.jpg", true);
        maps.rings = loadTexture(base + "_ring.png", false);
    }
    return maps;
}

bool Renderer::prepareSurfaceShader() {
    if (surfaceState == TraceState::Untried) {
        surfaceState = TraceState::Failed;
        if (sf::Shader::isAvailable() && surfaceShader.loadFromMemory(SURFACE_SHADER, sf::Shader::Type::Fragment))
            surfaceState = TraceState::Ready;
    }
    return surfaceState == TraceState::Ready;
}

bool Renderer::drawSurface(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame, const Body& body,
                           sf::Vector2f at, float radiusPx, const std::optional<Vector3D>& sun, double julianDay) {
    const spin::Model* model = spin::find(body.name);
    if (!model) return false;
    const Surface& maps = surfaceFor(body.name);
    if (!maps.color || !prepareSurfaceShader()) return false;

    // Which way the body faces right now
    const spin::Axes axes = spin::eclipticAxes(*model, julianDay);
    const Vector3D ax = frame.direction(axes.x), ay = frame.direction(axes.y), az = frame.direction(axes.z);
    auto local = [&](const Vector3D& v) { return Vector3D(v.dot(ax), v.dot(ay), v.dot(az)); };

    // The shader works in units of the body's equator radius
    const double polar = 1.0 - model->flattening;
    const double equatorial = body.radius / std::cbrt(polar);
    const Vector3D center = frame.place(body.position);
    const Vector3D eye = (camera.target - center) + camera.eyeOffset();  // done in double precision
    const double eyeDistance = eye.magnitude();
    const bool isSun = body.name == "Sun";
    Vector3D light = eye.normalized();  // no Sun: light it from the eye
    if (sun && !isSun && (*sun - center).lengthSquared() > 0.0) light = (*sun - center).normalized();

    // The area to draw on: a square around the body, or the whole view up close
    const bool rings = maps.rings.has_value();
    const double extent = rings ? SATURN_RING_OUT : 1.0;  // in body radii
    sf::FloatRect area = camera.viewport;
    if (eyeDistance > 4.0 * extent * equatorial) {
        const float reach = static_cast<float>(radiusPx / std::cbrt(polar) * extent) + 3.f;
        area = sf::FloatRect(at - sf::Vector2f(reach, reach), sf::Vector2f(2.f * reach, 2.f * reach));
    }

    sf::Shader& s = surfaceShader;
    const sf::Vector2f m = camera.middle();
    s.setUniform("uCenter", sf::Glsl::Vec2(m.x, static_cast<float>(target.getSize().y) - m.y));
    s.setUniform("uFocal", static_cast<float>(camera.focal()));
    s.setUniform("uEye", glsl(local(eye) / equatorial));
    s.setUniform("uRight", glsl(local(camera.rightAxis())));
    s.setUniform("uUp", glsl(local(camera.upAxis())));
    s.setUniform("uForward", glsl(local(camera.forwardAxis())));
    s.setUniform("uLight", glsl(local(light)));
    s.setUniform("uPolar", static_cast<float>(polar));
    s.setUniform("uPixel", static_cast<float>(eyeDistance / (camera.focal() * equatorial)));
    s.setUniform("uSun", isSun ? 1.f : 0.f);
    s.setUniform("uColor", *maps.color);
    s.setUniform("uHasNight", maps.night ? 1.f : 0.f);
    if (maps.night) s.setUniform("uNight", *maps.night);
    s.setUniform("uHasClouds", maps.clouds ? 1.f : 0.f);
    if (maps.clouds) s.setUniform("uClouds", *maps.clouds);
    s.setUniform("uHasHeight", maps.height ? 1.f : 0.f);
    if (maps.height) {
        const sf::Vector2u size = maps.height->getSize();
        s.setUniform("uHeight", *maps.height);
        s.setUniform("uHeightTexel", sf::Glsl::Vec2(1.f / static_cast<float>(size.x), 1.f / static_cast<float>(size.y)));
    } else {
        s.setUniform("uHeightTexel", sf::Glsl::Vec2(0.f, 0.f));
    }
    s.setUniform("uRelief", MOON_RELIEF);
    s.setUniform("uHasRings", rings ? 1.f : 0.f);
    if (rings) s.setUniform("uRings", *maps.rings);
    s.setUniform("uRingIn", SATURN_RING_IN);
    s.setUniform("uRingOut", SATURN_RING_OUT);

    sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
    quad[0].position = area.position;
    quad[1].position = area.position + sf::Vector2f(area.size.x, 0.f);
    quad[2].position = area.position + sf::Vector2f(0.f, area.size.y);
    quad[3].position = area.position + area.size;
    sf::RenderStates states;
    states.shader = &surfaceShader;
    target.draw(quad, states);
    return true;
}

// ---------------------------------------------------------------------------- Black holes

double Renderer::shadowPixels(const Camera& camera, const Vector3D& center, double mass) {
    const double rs = blackhole::schwarzschildRadiusAU(mass);
    if (rs <= 0.0) return 0.0;
    // The eye relative to the hole, worked out in double precision
    const Vector3D eye = (camera.target - center) + camera.eyeOffset();
    const double distance = std::max(eye.magnitude() / rs, 1.01);  // Rs
    // How big the shadow looks from here
    const double sine = std::min(1.0, blackhole::SHADOW_RADIUS / distance * std::sqrt(1.0 - 1.0 / distance));
    return camera.focal() * std::tan(std::min(std::asin(sine), 1.45));
}

Renderer::BlackHoleShot Renderer::drawBlackHole(sf::RenderTarget& target, const Camera& camera,
                                                const SceneFrame& frame, const BlackHoleLook& look,
                                                const BlackHoleSight& hole, bool mayTrace) {
    BlackHoleShot shot;
    shot.hole = hole;
    const double rs = blackhole::schwarzschildRadiusAU(hole.mass);
    if (rs <= 0.0) return shot;
    const Vector3D eye = (camera.target - hole.center) + camera.eyeOffset();
    const double distance = std::max(eye.magnitude() / rs, 1.01);  // Rs
    const double shadowPx = shadowPixels(camera, hole.center, hole.mass);

    // A spinning hole has its own light paths, unless light isn't bent at all. Gargantua is drawn at
    // spin 1 - DRAWN_SHORTFALL, which floats can hold, or as the film showed it
    std::optional<KerrPicture> spinning;
    if (hole.spin > 0.0 && look.bendLight) {
        KerrPicture k;
        k.shifts = !look.filmLook;
        k.shortfall = look.filmLook ? 1.0 - kerr::FILM_SPIN : std::max(1.0 - hole.spin, kerr::DRAWN_SHORTFALL);
        if (hole.orbiter) {
            const Vector3D toward = frame.toGalactic(hole.orbiter->center - hole.center);
            if (toward.lengthSquared() > 0.0) {
                k.hasOrbiter = true;
                k.orbiterDirection = toward.normalized();
                k.orbiterRadius = kerr::drawnOrbitRadius(hole.orbiter->radius, 1.0 - hole.spin, k.shortfall);
                k.orbiterSize = ORBITER_PX * (2.0 * distance) / camera.focal();  // GM/c^2 is half an Rs
            }
        }
        spinning = k;
    }

    // Up close, ray trace the whole view (the bending shows even if the hole is off screen)
    if (mayTrace && shadowPx >= TRACE_FROM_PX)
        shot.rayTraced = traceBlackHole(target, camera, frame, look, hole.axis, eye / rs, distance, nullptr,
                                        spinning ? &*spinning : nullptr);
    if (shot.rayTraced && spinning) {
        shot.spinning = true;
        shot.spinDrawn = 1.0 - spinning->shortfall;
        shot.filmLook = look.filmLook;
        shot.orbiterDrawn = spinning->hasOrbiter;
    }

    const Vector3D c = camera.toCamera(hole.center);
    if (!camera.inFront(c)) return shot;
    const sf::Vector2f p = camera.project(c);
    const float r = std::max(static_cast<float>(shadowPx), HOLE_MARKER);
    shot.visible = true;
    shot.at = p;
    shot.radius = 1.4f * r;
    shot.eyeDistance = distance * rs;
    if (!shot.rayTraced) {
        const Vector3D axis = frame.fromGalactic(hole.axis);
        drawFlatBlackHole(target, p, r, axis.dot(camera.rightAxis()), axis.dot(camera.upAxis()));
    }
    return shot;
}

void Renderer::drawJetBeam(sf::RenderTarget& target, const Camera& camera, const Vector3D& center,
                           const Vector3D& axis, double lorentz, double index, double lengthAU) const {
    const Vector3D eye = camera.target + camera.eyeOffset();
    const Vector3D toEye = (eye - center).normalized();
    // The brightest a side can look is head-on. Each side is measured against that, on a log curve
    const double peak = std::pow(quasar::dopplerFactor(lorentz, 0.0), 2.0 + index);
    for (const double side : {1.0, -1.0}) {
        const Vector3D along = axis * side;
        const double angle = std::acos(std::clamp(along.dot(toEye), -1.0, 1.0));
        const double boost = std::pow(quasar::dopplerFactor(lorentz, angle), 2.0 + index);
        const double level = std::clamp(1.0 + std::log10(boost / peak) / JET_BEAM_DECADES, 0.0, 1.0);
        if (level <= 0.0) continue;

        // From the hole out, cut where it passes behind the eye. fromAU and toAU say how far along the
        // jet the part left over starts and ends
        const Vector3D full0 = camera.toCamera(center), full1 = camera.toCamera(center + along * lengthAU);
        Vector3D start = full0, end = full1;
        if (!camera.clip(start, end)) continue;
        const double fromAU = (start - full0).magnitude(), toAU = (end - full0).magnitude();
        const float widest = 0.5f * camera.viewport.size.y;

        // A wide faint glow and a narrow bright core, each a cone in pieces, fading out toward the far end.
        // Light adds up
        auto band = [&](double spread, float minPx, double alpha) {
            sf::VertexArray strip(sf::PrimitiveType::TriangleStrip);
            for (int i = 0; i <= JET_BEAM_PIECES; ++i) {
                const double t = static_cast<double>(i) / JET_BEAM_PIECES;
                const double s = fromAU + (toAU - fromAU) * t;  // AU along the jet
                const Vector3D c = start + (end - start) * t;
                const sf::Vector2f p = camera.project(c);
                // Which way is across the beam on screen here: square to the next piece, or the last one
                const double tn = static_cast<double>(i < JET_BEAM_PIECES ? i + 1 : i - 1) / JET_BEAM_PIECES;
                sf::Vector2f d = camera.project(start + (end - start) * tn) - p;
                if (i == JET_BEAM_PIECES) d = -d;
                const float dl = std::sqrt(d.x * d.x + d.y * d.y);
                if (dl < 1e-3f) continue;
                const sf::Vector2f n(-d.y / dl, d.x / dl);
                const float half = std::clamp(static_cast<float>(spread * s * camera.focal() / c.z), minPx, widest);
                const sf::Color color(JET_BEAM_COLOR.r, JET_BEAM_COLOR.g, JET_BEAM_COLOR.b,
                                      static_cast<std::uint8_t>(std::clamp(alpha * level * (1.0 - s / lengthAU),
                                                                           0.0, 255.0)));
                strip.append(sf::Vertex{p + n * half, color});
                strip.append(sf::Vertex{p - n * half, color});
            }
            sf::RenderStates states;
            states.blendMode = sf::BlendAdd;
            target.draw(strip, states);
        };
        band(JET_BEAM_GLOW_SPREAD, JET_BEAM_GLOW_MIN_PX, 60.0);
        band(JET_BEAM_CORE_SPREAD, JET_BEAM_CORE_MIN_PX, 230.0);
    }
}

void Renderer::drawQuasarGlow(sf::RenderTarget& target, const Camera& camera, const Vector3D& center) const {
    const std::optional<sf::Vector2f> p = camera.toScreen(center);
    if (!p) return;
    // A soft round light: bright in the middle, nothing at the rim. Light adds up
    auto spot = [&](float radius, sf::Color middle) {
        constexpr int SIDES = 40;
        sf::VertexArray fan(sf::PrimitiveType::TriangleFan, SIDES + 2);
        fan[0] = sf::Vertex{*p, middle};
        const sf::Color rim(middle.r, middle.g, middle.b, 0);
        for (int i = 0; i <= SIDES; ++i) {
            const float a = 2.f * static_cast<float>(units::PI) * static_cast<float>(i) / SIDES;
            fan[i + 1] = sf::Vertex{*p + sf::Vector2f(std::cos(a), std::sin(a)) * radius, rim};
        }
        sf::RenderStates states;
        states.blendMode = sf::BlendAdd;
        target.draw(fan, states);
    };
    spot(QUASAR_GLOW_HALO_PX, sf::Color(150, 185, 255, 70));
    spot(QUASAR_GLOW_CORE_PX, sf::Color(235, 242, 255, 230));
}

// ---------------------------------------------------------------------------- Neutron stars

double Renderer::neutronStarPixels(const Camera& camera, const Vector3D& center, double mass, double radiusAU) {
    const double rs = blackhole::schwarzschildRadiusAU(mass);
    if (rs <= 0.0 || radiusAU <= rs) return 0.0;
    const Vector3D eye = (camera.target - center) + camera.eyeOffset();  // done in double precision
    const double surface = radiusAU / rs;                                 // Rs
    const double distance = std::max(eye.magnitude() / rs, 1.0001 * surface);
    // Seen from far away it looks R / sqrt(1 - Rs/R) in radius. From a distance D the angle
    // shrinks the same way a hole's shadow does
    const double apparent = surface / std::sqrt(1.0 - 1.0 / surface);
    const double sine = std::min(1.0, apparent / distance * std::sqrt(1.0 - 1.0 / distance));
    return camera.focal() * std::tan(std::min(std::asin(sine), 1.45));
}

Renderer::StarFace Renderer::faceFor(const NeutronStarSight::Star& star, double rsAU, const Vector3D& origin,
                                     double turns, const SceneFrame& frame) {
    StarFace face;
    face.surface = star.radius / rsAU;
    face.rsRatio = blackhole::schwarzschildRadiusAU(star.mass) / rsAU;
    face.center = frame.toGalactic(star.center - origin) / rsAU;
    // The star's axes right now. Longitude 0 and the magnetic axis turn around the spin axis
    face.spinAxis = star.spinAxis.normalized();
    Vector3D zero = Vector3D(0.0, 0.0, 1.0).cross(face.spinAxis);
    if (zero.lengthSquared() < 1e-12) zero = Vector3D(1.0, 0.0, 0.0).cross(face.spinAxis);
    zero = zero.normalized();
    const Vector3D east = face.spinAxis.cross(zero);
    const double angle = 2.0 * units::PI * turns;
    face.spinZero = zero * std::cos(angle) + east * std::sin(angle);
    face.magnetic = face.spinAxis * std::cos(MAGNETIC_TILT) + face.spinZero * std::sin(MAGNETIC_TILT);
    // Field line 0 lies in the plane of the two axes, on the spin axis's side, so the lines turn with the star
    face.fieldRef = (face.spinAxis - face.magnetic * face.spinAxis.dot(face.magnetic)).normalized();
    face.velocity = star.velocity / units::SPEED_OF_LIGHT;
    return face;
}

bool Renderer::drawNeutronStar(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                               const NeutronStarSight& sight) {
    const NeutronStarSight::Star& star = sight.first;
    // Traced once either star looks big enough: the first isn't always the bigger-looking one
    double pixels = neutronStarPixels(camera, star.center, star.mass, star.radius);
    if (sight.second)
        pixels = std::max(pixels, neutronStarPixels(camera, sight.second->center, sight.second->mass,
                                                     sight.second->radius));
    if (pixels < NEUTRON_TRACE_FROM_PX) return false;
    const double rs = blackhole::schwarzschildRadiusAU(star.mass);
    const Vector3D eye = (camera.target - star.center) + camera.eyeOffset();
    const double distance = eye.magnitude() / rs;  // Rs
    if (distance <= star.radius / rs) return false;  // the eye is inside the star
    if (sight.second &&
        ((camera.target - sight.second->center) + camera.eyeOffset()).magnitude() <= sight.second->radius)
        return false;  // or inside the second one

    StarPicture picture;
    picture.first = faceFor(star, rs, star.center, sight.turns, frame);
    // The second star starts half a turn on, so the two don't turn in step
    if (sight.second) {
        picture.second = faceFor(*sight.second, rs, star.center, sight.turns + 0.5, frame);
        // Each stretches the other along the line between them
        const double apart = (sight.second->center - star.center).magnitude();
        picture.first.tide = neutronstar::tidalStretch(star.mass, sight.second->mass, apart);
        picture.second->tide = neutronstar::tidalStretch(sight.second->mass, star.mass, apart);
    }
    // Grid lines about a pixel wide: one pixel covers this many radians of the star facing us
    const double surface = picture.first.surface;
    const double pixel = (distance - surface) / (camera.focal() * surface);
    picture.lineWidth = std::clamp(1.2 * pixel, 0.003, 0.06);
    picture.viewDistance = camera.distance / rs;
    picture.fieldLines = sight.fieldLines;
    picture.glare = sight.glare;

    // No gas, and nothing to brighten
    const BlackHoleLook look{2, sight.bendLight, sight.doppler, 0.f};
    return traceBlackHole(target, camera, frame, look, picture.first.spinAxis, eye / rs, distance, &picture);
}

// ---------------------------------------------------------------------------- Ray tracing

bool Renderer::prepareRayTracing() {
    if (traceState == TraceState::Untried) {
        traceState = TraceState::Failed;
        prepareSky();  // loads the map, or a black stand-in if it can't
        if (sf::Shader::isAvailable() && skyMap &&
            blackHoleShader.loadFromMemory(BLACK_HOLE_SHADER, sf::Shader::Type::Fragment))
            traceState = TraceState::Ready;
    }
    return traceState == TraceState::Ready;
}

void Renderer::prepareDiskFlux(double shortfall) {
    if (shortfall == diskFluxShortfall) return;
    // Samples closer together near the inner edge, where the brightness rises from 0 to its peak: sample k
    // is at in + (out - in) (k / 63)^2. The shader's kerrFlux reads them back the same way
    const double in = kerr::innermostStableOrbit(shortfall);
    const std::size_t n = diskFluxTable.size();
    std::array<double, 64> flux{};
    double peak = 0.0;
    for (std::size_t k = 0; k < n; ++k) {
        const double u = static_cast<double>(k) / static_cast<double>(n - 1);
        flux[k] = kerr::diskFlux(in + (KERR_DISK_OUT - in) * u * u, shortfall);
        peak = std::max(peak, flux[k]);
    }
    for (std::size_t k = 0; k < n; ++k) diskFluxTable[k] = peak > 0.0 ? static_cast<float>(flux[k] / peak) : 0.f;
    diskFluxShortfall = shortfall;
}

bool Renderer::traceBlackHole(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                              const BlackHoleLook& look, const Vector3D& holeAxis, const Vector3D& eyeRs,
                              double distanceRs, const StarPicture* stars, const KerrPicture* spinning) {
    if (!prepareRayTracing()) return false;
    const StarFace* star = stars ? &stars->first : nullptr;
    const StarFace* second = stars && stars->second ? &*stars->second : nullptr;

    // Everything in Galactic coordinates, like the sky map
    const Vector3D eye = frame.toGalactic(eyeRs);
    const Vector3D right = frame.toGalactic(camera.rightAxis());
    const Vector3D up = frame.toGalactic(camera.upAxis());
    const Vector3D forward = frame.toGalactic(camera.forwardAxis());
    const sf::FloatRect& vp = camera.viewport;

    // Only redraw when something changed. For a black hole, where the eye is counts as the view.
    // Neutron stars move on their own, so for them only the camera's own settings do, and their
    // motion below asks for a new picture without dropping to half resolution
    const Vector3D axis = holeAxis.normalized();
    const std::array<double, 25> key = {star ? 0.0 : eye.x / distanceRs,
                                        star ? 0.0 : eye.y / distanceRs,
                                        star ? 0.0 : eye.z / distanceRs,
                                        std::log(star ? stars->viewDistance : distanceRs),
                                        right.x,
                                        right.y,
                                        right.z,
                                        up.x,
                                        up.y,
                                        up.z,
                                        static_cast<double>(look.look),
                                        look.bendLight ? 1.0 : 0.0,
                                        look.doppler ? 1.0 : 0.0,
                                        static_cast<double>(look.brightness),
                                        static_cast<double>(vp.size.x),
                                        static_cast<double>(vp.size.y),
                                        axis.x,
                                        axis.y,
                                        axis.z,
                                        star ? star->surface : 0.0,
                                        static_cast<double>(skyBrightness),
                                        look.jetLorentz,
                                        look.jetIndex,
                                        spinning ? spinning->shortfall : 2.0,
                                        spinning && !spinning->shifts ? 1.0 : 0.0};
    bool changed = !tracedOnce;
    for (std::size_t i = 0; i < key.size() && !changed; ++i) changed = std::abs(key[i] - traceKey[i]) > 1e-9;
    if (changed) {
        traceKey = key;
        sinceChanged.restart();
    }
    // Neutron stars that move or turn need a new picture every frame, but the view stays still,
    // so it doesn't drop to half resolution
    std::array<double, 24> motion{};
    if (star) {
        const Vector3D center = second ? second->center : Vector3D();
        const Vector3D zero = second ? second->spinZero : Vector3D();
        motion = {eye.x, eye.y, eye.z,
                  star->spinZero.x, star->spinZero.y, star->spinZero.z,
                  star->magnetic.x, star->magnetic.y, star->magnetic.z,
                  star->velocity.x, star->velocity.y, star->velocity.z,
                  center.x, center.y, center.z,
                  zero.x, zero.y, zero.z,
                  stars->fieldLines ? 1.0 : 0.0, stars->glare ? 1.0 : 0.0, stars->lineWidth,
                  0.0, 0.0, 0.0};
    }
    // Miller's planet goes round, so the picture is drawn again as it moves
    if (spinning && spinning->hasOrbiter) {
        motion[21] = spinning->orbiterDirection.x;
        motion[22] = spinning->orbiterDirection.y;
        motion[23] = spinning->orbiterDirection.z;
    }
    bool moved = false;
    for (std::size_t i = 0; i < motion.size() && !moved; ++i) moved = std::abs(motion[i] - motionKey[i]) > 1e-9;
    if (moved) motionKey = motion;
    // Half resolution while the view is moving, so it stays smooth
    const float scale = sinceChanged.getElapsedTime().asSeconds() > SETTLE_SECONDS ? 1.f : 0.5f;

    if (changed || moved || scale != tracedScale) {
        const sf::Vector2u size(std::max(1u, static_cast<unsigned>(std::lround(vp.size.x * scale))),
                                std::max(1u, static_cast<unsigned>(std::lround(vp.size.y * scale))));
        if (traced.getSize() != size) {
            if (!traced.resize(size)) {
                traceState = TraceState::Failed;
                return false;
            }
            traced.setSmooth(true);
        }
        const float w = static_cast<float>(size.x), h = static_cast<float>(size.y);

        // Two directions at right angles to the gas's axis
        Vector3D axis1 = Vector3D(0.0, 0.0, 1.0).cross(axis);
        if (axis1.lengthSquared() < 1e-12) axis1 = Vector3D(1.0, 0.0, 0.0).cross(axis);
        axis1 = axis1.normalized();
        const Vector3D axis2 = axis.cross(axis1);

        sf::Shader& s = blackHoleShader;
        s.setUniform("uCenter", sf::Glsl::Vec2(0.5f * w, 0.5f * h));
        s.setUniform("uFocal", static_cast<float>(camera.focal() * h / vp.size.y));
        s.setUniform("uEye", glsl(eye));
        s.setUniform("uRight", glsl(right));
        s.setUniform("uUp", glsl(up));
        s.setUniform("uForward", glsl(forward));
        s.setUniform("uAxis", glsl(axis));
        s.setUniform("uAxis1", glsl(axis1));
        s.setUniform("uAxis2", glsl(axis2));
        s.setUniform("uLook", static_cast<float>(look.look));
        s.setUniform("uBend", look.bendLight ? 1.f : 0.f);
        s.setUniform("uDoppler", look.doppler ? 1.f : 0.f);
        s.setUniform("uExposure", static_cast<float>(std::pow(2.0, static_cast<double>(look.brightness))));
        // How deep the eye sits in gravity, as Rs / r, with a second star's share added
        double depth = 1.0 / distanceRs;
        if (second) depth += second->rsRatio / std::max((eye - second->center).magnitude(), second->surface);
        s.setUniform("uEyeShift", static_cast<float>(1.0 / std::sqrt(std::max(1.0 - depth, 1e-6))));
        // Rays escape past here. With field lines it's far enough out for the whole beams, and with
        // a second star, far enough out to take it in
        double escape = std::max(1.1 * distanceRs, 40.0);
        if (star && stars->fieldLines) escape = std::max(escape, 1.05 * BEAM_RADII * star->surface);
        if (look.jetLorentz > 0.0) escape = std::max(escape, 1.05 * JET_LENGTH_RS);  // the whole jet
        if (second) {
            const double reach = second->center.magnitude();
            escape = std::max(escape, 1.5 * reach + 2.0 * second->surface);
            if (stars->fieldLines) escape = std::max(escape, 1.05 * (reach + BEAM_RADII * second->surface));
        }
        s.setUniform("uEscape", static_cast<float>(escape));
        s.setUniform("uSky", skyTexture());
        s.setUniform("uSkyBrightness", skyBrightness);

        // The neutron stars. For a black hole these are placeholders the shader doesn't use
        const StarFace none{};
        const StarFace& a = star ? *star : none;
        const StarFace& b = second ? *second : none;
        s.setUniform("uSurface", star ? static_cast<float>(a.surface) : 0.f);
        s.setUniform("uSpinAxis", glsl(star ? a.spinAxis : Vector3D(0.0, 0.0, 1.0)));
        s.setUniform("uSpinZero", glsl(star ? a.spinZero : Vector3D(1.0, 0.0, 0.0)));
        s.setUniform("uMagnetic", glsl(star ? a.magnetic : Vector3D(0.0, 0.0, 1.0)));
        s.setUniform("uFieldRef", glsl(star ? a.fieldRef : Vector3D(1.0, 0.0, 0.0)));
        s.setUniform("uVelocity", glsl(a.velocity));
        s.setUniform("uCapCos", static_cast<float>(std::cos(CAP_RADIUS)));
        s.setUniform("uLineWidth", stars ? static_cast<float>(stars->lineWidth) : 0.f);
        s.setUniform("uCompanion", second ? 1.f : 0.f);
        s.setUniform("uCenter2", glsl(b.center));
        s.setUniform("uMass2", second ? static_cast<float>(b.rsRatio) : 0.f);
        s.setUniform("uSurface2", second ? static_cast<float>(b.surface) : 0.f);
        s.setUniform("uSpinAxis2", glsl(second ? b.spinAxis : Vector3D(0.0, 0.0, 1.0)));
        s.setUniform("uSpinZero2", glsl(second ? b.spinZero : Vector3D(1.0, 0.0, 0.0)));
        s.setUniform("uMagnetic2", glsl(second ? b.magnetic : Vector3D(0.0, 0.0, 1.0)));
        s.setUniform("uFieldRef2", glsl(second ? b.fieldRef : Vector3D(1.0, 0.0, 0.0)));
        s.setUniform("uVelocity2", glsl(b.velocity));
        s.setUniform("uTide", static_cast<float>(a.tide));
        s.setUniform("uTide2", static_cast<float>(b.tide));
        s.setUniform("uFieldLines", stars && stars->fieldLines ? 1.f : 0.f);
        s.setUniform("uGlare", stars && stars->glare ? 1.f : 0.f);
        // Where each shell of field lines crosses the magnetic equator: L = R / sin^2 of its foot's angle
        float shells[4];
        for (int k = 0; k < 4; ++k) {
            const double foot = std::sin(FIELD_LINE_FEET[k] * units::DEG);
            shells[k] = static_cast<float>(1.0 / (foot * foot));
        }
        s.setUniform("uShells", sf::Glsl::Vec4(shells[0], shells[1], shells[2], shells[3]));
        s.setUniform("uBeam", sf::Glsl::Vec2(static_cast<float>(BEAM_HALF_WIDTH), static_cast<float>(BEAM_RADII)));
        s.setUniform("uJetBeta", look.jetLorentz > 1.0 ? static_cast<float>(quasar::speedFromLorentz(look.jetLorentz)) : 0.f);
        s.setUniform("uJetIndex", static_cast<float>(look.jetIndex));
        s.setUniform("uJetLength", static_cast<float>(JET_LENGTH_RS));

        // A spinning hole. The shader works in GM/c^2 in the hole's own frame, axis1, axis2, axis
        float spin = 0.f, shortfall = 1.f, diskIn = 6.f, capture = 3.f;
        Vector3D planet;
        float planetSize = 0.f;
        if (spinning) {
            const double a = 1.0 - spinning->shortfall;
            spin = static_cast<float>(a);
            shortfall = static_cast<float>(spinning->shortfall);
            diskIn = static_cast<float>(kerr::innermostStableOrbit(spinning->shortfall));
            capture = static_cast<float>(kerr::captureRadius(spinning->shortfall));
            prepareDiskFlux(spinning->shortfall);
            auto local = [&](const Vector3D& g) { return Vector3D(g.dot(axis1), g.dot(axis2), g.dot(axis)); };
            // The eye's own shift, for a clock standing still there: 1 / sqrt(1 - 2r / Sigma), with
            // Sigma = r^2 + a^2 cos^2(theta). The film's look has none
            const Vector3D e = local(eye) * 2.0;
            const double r = kerr::radiusAt(kerr::Vec<double>{e.x, e.y, e.z}, a);
            const double c = r > 0.0 ? e.z / r : 0.0;
            const double sigma = r * r + a * a * c * c;
            const double eyeShift = spinning->shifts ? 1.0 / std::sqrt(std::max(1.0 - 2.0 * r / sigma, 1e-6)) : 1.0;
            s.setUniform("uEyeShift", static_cast<float>(eyeShift));
            if (spinning->hasOrbiter) {
                // In the equator, at its own angle round the axis. In these coordinates a point at
                // Boyer-Lindquist r in the equator is sqrt(r^2 + a^2) from the middle
                const Vector3D d = local(spinning->orbiterDirection);
                const double around = std::atan2(d.y, d.x);
                const double ro = spinning->orbiterRadius;
                planet = Vector3D(std::cos(around), std::sin(around), 0.0) * std::sqrt(ro * ro + a * a);
                planetSize = static_cast<float>(spinning->orbiterSize);
            }
        }
        s.setUniform("uSpin", spin);
        s.setUniform("uShortfall", shortfall);
        s.setUniform("uShifts", spinning && !spinning->shifts ? 0.f : 1.f);
        s.setUniform("uDiskIn", diskIn);
        s.setUniform("uCapture", capture);
        s.setUniformArray("uFlux", diskFluxTable.data(), diskFluxTable.size());
        s.setUniform("uPlanet", glsl(planet));
        s.setUniform("uPlanetRadius", planetSize);

        // One rectangle over the whole picture; the shader colors every pixel
        sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
        quad[0].position = sf::Vector2f(0.f, 0.f);
        quad[1].position = sf::Vector2f(w, 0.f);
        quad[2].position = sf::Vector2f(0.f, h);
        quad[3].position = sf::Vector2f(w, h);
        sf::RenderStates states;
        states.shader = &blackHoleShader;
        traced.clear(sf::Color::Black);
        traced.draw(quad, states);
        traced.display();
        tracedScale = scale;
        tracedOnce = true;
    }

    sf::Sprite picture(traced.getTexture());
    const sf::Vector2u size = traced.getSize();
    picture.setPosition(vp.position);
    picture.setScale(sf::Vector2f(vp.size.x / static_cast<float>(size.x), vp.size.y / static_cast<float>(size.y)));
    target.draw(picture);
    return true;
}

void Renderer::drawFlatBlackHole(sf::RenderTarget& target, sf::Vector2f at, float radius, double spinX,
                                 double spinY) const {
    constexpr int SEGMENTS = 96;
    const float w = 0.4f * radius;
    // The side of the ring moving toward us is brighter
    auto brightness = [&](double angle) { return 0.62 + 0.6 * (spinX * std::sin(angle) + spinY * std::cos(angle)); };
    // A colored band around the hole
    auto band = [&](float inner, float outer, auto innerColor, auto outerColor) {
        sf::VertexArray strip(sf::PrimitiveType::TriangleStrip, 2 * (SEGMENTS + 1));
        for (int i = 0; i <= SEGMENTS; ++i) {
            const double angle = 2.0 * units::PI * i / SEGMENTS;
            const sf::Vector2f dir(static_cast<float>(std::cos(angle)), static_cast<float>(std::sin(angle)));
            const double g = brightness(angle);
            strip[2 * i] = sf::Vertex{at + dir * inner, innerColor(g)};
            strip[2 * i + 1] = sf::Vertex{at + dir * outer, outerColor(g)};
        }
        target.draw(strip);
    };

    // A soft glow, then the ring, brightest at its inner edge
    band(radius, 2.6f * radius, [](double) { return sf::Color(255, 150, 70, 56); },
         [](double) { return sf::Color(255, 150, 70, 0); });
    band(radius + 0.15f * w, radius + 1.05f * w, [](double g) { return holeColor(0.45 * g); },
         [](double g) { return holeColor(0.45 * g); });
    band(radius + 0.025f * w, radius + 0.575f * w, [](double g) { return holeColor(0.8 * g); },
         [](double g) { return holeColor(0.8 * g); });
    band(radius, radius + std::max(1.f, 0.2f * w), [](double g) { return holeColor(g + 0.35); },
         [](double g) { return holeColor(g + 0.35); });
    drawDisc(target, at, radius, sf::Color::Black);
}

void Renderer::drawPlane(sf::RenderTarget& target, const Camera& camera, const Vector3D& a, const Vector3D& b,
                         sf::Color color) const {
    constexpr int HALF = 8;             // lines on each side of the middle one
    constexpr double EXTENT = 1.5;      // how far the lines reach from the middle, in viewing distances
    const double extent = EXTENT * camera.distance;

    // Camera coordinates of a point given relative to the target. Like Camera::toCamera, but without
    // adding the target first: in the galaxy view it can be a million AU out, and adding it and taking
    // it off again would cost digits when zoomed in close
    const Vector3D eye = camera.eyeOffset();
    auto toCamera = [&](const Vector3D& offset) {
        const Vector3D d = offset - eye;
        return Vector3D(d.dot(camera.rightAxis()), d.dot(camera.upAxis()), d.dot(camera.forwardAxis()));
    };

    sf::VertexArray lines(sf::PrimitiveType::Lines);
    // One piece of a line, its alpha going from alphaFrom to alphaTo, cut where it goes behind the eye
    auto piece = [&](const Vector3D& from, const Vector3D& to, double alphaFrom, double alphaTo) {
        const Vector3D start = toCamera(from), end = toCamera(to);
        Vector3D p = start, q = end;
        if (!camera.clip(p, q)) return;
        const double span = (end - start).magnitude();
        auto alphaAt = [&](const Vector3D& c) {
            const double k = span > 0.0 ? (c - start).magnitude() / span : 0.0;
            return static_cast<std::uint8_t>(std::lround(alphaFrom + (alphaTo - alphaFrom) * k));
        };
        lines.append(sf::Vertex{camera.project(p), sf::Color(color.r, color.g, color.b, alphaAt(p))});
        lines.append(sf::Vertex{camera.project(q), sf::Color(color.r, color.g, color.b, alphaAt(q))});
    };

    // Each line is brightest where it crosses the middle line across it, and fades to nothing at
    // its ends, so the plane fades out all round
    for (int i = -HALF; i <= HALF; ++i) {
        const double u = extent * i / HALF;
        const double peak = color.a * (1.0 - std::abs(static_cast<double>(i)) / HALF);
        if (peak < 1.0) continue;
        piece(a * u - b * extent, a * u, 0.0, peak);
        piece(a * u, a * u + b * extent, peak, 0.0);
        piece(b * u - a * extent, b * u, 0.0, peak);
        piece(b * u, b * u + a * extent, peak, 0.0);
    }
    target.draw(lines);
}
