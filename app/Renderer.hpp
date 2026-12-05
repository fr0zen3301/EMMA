#pragma once
#include "Camera.hpp"
#include "SceneFrame.hpp"
#include "SpacetimeSheet.hpp"
#include "emma/Body.hpp"
#include "emma/GalaxyModel.hpp"
#include "emma/Simulation.hpp"
#include <SFML/Graphics.hpp>
#include <array>
#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Draws everything on screen with SFML
class Renderer {
public:
    static constexpr sf::Color SPACE_COLOR{4, 4, 9};  // the window's background
    // A second neutron star closer than this many of the first one's radii shares its
    // ray-traced picture, with its pull added
    static constexpr double NEUTRON_PAIR_REACH = 200.0;

    // How a black hole looks up close
    struct BlackHoleLook {
        int look = 0;            // 0 = Sgr A*'s real gas, 1 = a thin disk, 2 = nothing
        bool bendLight = true;   // false = light goes straight, to show what gravity does
        bool doppler = true;     // moving gas changes color and brightness
        float brightness = 0.f;  // log2 of the exposure
        double jetLorentz = 0.0; // a jet along the hole's axis, moving with this Lorentz factor; 0 = no jet
        double jetIndex = 0.0;   // the jet's spectral index: its light falls as frequency^-jetIndex
        bool filmLook = false;   // a spinning hole as Interstellar showed Gargantua: spin 0.6, no shifts
    };

    // A black hole to draw: a black-hole body, or Sgr A* as seen from the solar system
    struct BlackHoleSight {
        emma::Vector3D center;    // scene coordinates
        double mass = 0.0;        // Msun
        double spin = 0.0;        // above 0, it's ray traced with a spinning hole's light paths
        emma::Vector3D axis;      // the axis its gas turns around, and it spins round (Galactic coordinates)
        std::string name;         // empty for a hole you added
        std::string kind;
        int body = -1;            // its index among the bodies; -1 for the solar system's Sgr A*
        // A body on an exact orbit round it, drawn in its ray-traced picture: Miller's planet
        struct Orbiter {
            emma::Vector3D center;  // scene coordinates
            double radius = 0.0;    // its Boyer-Lindquist r, in GM/c^2
            int body = -1;          // its index among the bodies
        };
        std::optional<Orbiter> orbiter;
    };

    // A neutron star to ray trace up close, and a second one close enough to share its picture
    struct NeutronStarSight {
        struct Star {
            emma::Vector3D center;    // scene coordinates
            double mass = 0.0;        // Msun
            double radius = 0.0;      // AU
            emma::Vector3D spinAxis;  // Galactic coordinates
            emma::Vector3D velocity;  // AU per day, Galactic coordinates
        };
        Star first;
        std::optional<Star> second;  // drawn in the same picture, its pull added to the first's
        double turns = 0.0;          // how far the drawn stars have turned, in turns
        bool bendLight = true;       // false = light goes straight, to show what gravity does
        bool doppler = true;         // a moving star looks brighter coming toward you
        bool fieldLines = false;     // draw the field lines and beams, a diagram
        bool glare = false;          // add a camera's glare round the stars
    };

    // Where a black hole ended up on screen, for its label, tooltip and clicks
    struct BlackHoleShot {
        bool visible = false;     // in front of the eye
        sf::Vector2f at;          // pixels
        float radius = 0.f;       // pixels
        bool rayTraced = false;
        double eyeDistance = 0.0; // AU
        bool spinning = false;    // ray traced with a spinning hole's light paths
        double spinDrawn = 0.0;   // the spin it was drawn with
        bool filmLook = false;    // as the film showed it
        bool orbiterDrawn = false; // its orbiter is in the picture, so it isn't drawn as a marker too
        BlackHoleSight hole;
    };

    // Where to look for the textures folder
    void setAssetFolder(const std::filesystem::path& exeDir) { assetFolder = exeDir; }

    // Draws the sky behind everything, as seen from observerPc: where the camera is in the Galaxy,
    // in parsecs from the Sun (Galactic). The far sky image fades out away from the Sun into the
    // Milky Way painted from the model, with the Galactic center at centerPc, and the stars within
    // 100 pc are painted where they'd be from there. sunIsBody: the scene has the Sun as a body, so
    // it isn't painted as a star too. brightness is the Sky slider, 1 as converted and 0 off; the
    // ray tracer uses it too. Draws nothing if the sky can't be loaded
    void drawStarfield(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame, float brightness,
                       const emma::Vector3D& observerPc, const emma::Vector3D& centerPc, bool sunIsBody);
    // Draws the grid. With masses and a sheetDepth above 0, it bends where clocks run slower.
    // Returns psi at the middle of the view, the wells added up (the clock readout counts the
    // nearest body exactly instead, with sheet::clockSlowdownAt)
    // opacity scales how strongly it's drawn, 1 as usual and 0 not at all
    double drawGrid(sf::RenderTarget& target, const Camera& camera, const std::vector<sheet::Mass>& masses = {},
                    double sheetDepth = 0.0, double opacity = 1.0);
    // Every body's trail, except the one at index skip, drawn inside a traced hole's picture
    void drawTrails(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                    const std::vector<emma::Body>& bodies, int skip = -1);
    // Draws the bodies. Big enough ones show their real surface. Black holes are drawn separately,
    // and so are the bodies at indexes skip and skipAlso, ray-traced neutron stars
    void drawBodies(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                    const std::vector<emma::Body>& bodies, double julianDay, int skip = -1, int skipAlso = -1);
    void drawFlashes(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                     const std::vector<emma::MergeFlash>& flashes) const;
    // A dashed line between two points in scene coordinates
    void drawRay(sf::RenderTarget& target, const Camera& camera, const emma::Vector3D& from,
                 const emma::Vector3D& to, sf::Color color);
    void drawPath(sf::RenderTarget& target, const Camera& camera, const std::vector<emma::Vector3D>& path,
                  emma::Rgb color);
    // A flat grid through the point the camera looks at, spanned by the unit directions a and b and
    // fading toward its edges. It stays the same size on screen as you zoom. The galaxy view draws
    // the ecliptic with it while you place a body, since clicks land there and not on the grid
    void drawPlane(sf::RenderTarget& target, const Camera& camera, const emma::Vector3D& a, const emma::Vector3D& b,
                   sf::Color color) const;
    void drawGhost(sf::RenderTarget& target, sf::Vector2f at, float radius, emma::Rgb color) const;
    void drawArrow(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to, sf::Color color) const;

    // Draws a black hole: ray traced if it's big enough and mayTrace is true, otherwise a
    // small ring. Only one can be ray traced at a time
    BlackHoleShot drawBlackHole(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                                const BlackHoleLook& look, const BlackHoleSight& hole, bool mayTrace);
    // How big a hole's shadow looks on screen, in pixels
    static double shadowPixels(const Camera& camera, const emma::Vector3D& center, double mass);
    // A quasar's jet seen from outside the ray tracer's range: a beam each way along axis (scene coordinates,
    // unit length), lengthAU long, moving with Lorentz factor lorentz. Each side is as bright as its Doppler
    // factor to the power 2 + index makes it, on a logarithmic curve, so the side coming toward you shows and
    // the other doesn't
    void drawJetBeam(sf::RenderTarget& target, const Camera& camera, const emma::Vector3D& center,
                     const emma::Vector3D& axis, double lorentz, double index, double lengthAU) const;
    // A quasar's own light round the hole, a soft glow a few pixels wide, for when it isn't ray traced
    void drawQuasarGlow(sf::RenderTarget& target, const Camera& camera, const emma::Vector3D& center) const;

    // Ray traces a neutron star over the whole view, with its companion if it has one, when the
    // first looks big enough. False if it doesn't, or ray tracing isn't available: then both
    // are drawn as plain bodies
    bool drawNeutronStar(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                         const NeutronStarSight& sight);
    // How big a neutron star looks on screen, in pixels, its light's bending included
    static double neutronStarPixels(const Camera& camera, const emma::Vector3D& center, double mass,
                                    double radiusAU);

    // How big to draw a body: its true size up close, otherwise a marker sized by its mass
    static float screenRadius(double mass, double radiusAU, double pxPerAU);

private:
    // Adds a line between two points, cut off where it goes behind the camera
    void addSegment(const Camera& camera, emma::Vector3D a, emma::Vector3D b, sf::Color ca, sf::Color cb);

    // A neutron star for the shader. Lengths are in the first star's Rs, directions Galactic
    struct StarFace {
        double surface = 0.0;      // its radius
        double rsRatio = 1.0;      // its Rs, as a share of the first star's
        emma::Vector3D center;     // relative to the first star; zero for the first star itself
        emma::Vector3D spinAxis;
        emma::Vector3D spinZero;   // where its longitude 0 points right now
        emma::Vector3D magnetic;   // its magnetic axis right now
        emma::Vector3D fieldRef;   // across the magnetic axis, where field line 0 lies
        emma::Vector3D velocity;   // as a fraction of c
        double tide = 0.0;         // how much the other star stretches it, neutronstar::tidalStretch
    };
    // The one or two neutron stars in a ray-traced picture, and how they're drawn
    struct StarPicture {
        StarFace first;
        std::optional<StarFace> second;
        double lineWidth = 0.0;     // half a grid line's width, in radians
        double viewDistance = 0.0;  // the camera's distance from what it looks at, in the first star's Rs
        bool fieldLines = false;
        bool glare = false;
    };
    // One star's face, measured from origin in units of rsAU, turned turns turns
    static StarFace faceFor(const NeutronStarSight::Star& star, double rsAU, const emma::Vector3D& origin,
                            double turns, const SceneFrame& frame);

    // A spinning hole for the shader's traceKerr. Lengths in GM/c^2
    struct KerrPicture {
        double shortfall = 1.0;          // 1 - a, for the spin it's drawn with
        bool shifts = true;              // false: the film's look, without Doppler or gravitational shifts
        bool hasOrbiter = false;
        emma::Vector3D orbiterDirection; // from the hole to the orbiter, Galactic, unit length
        double orbiterRadius = 0.0;      // the Boyer-Lindquist r it's drawn at
        double orbiterSize = 0.0;        // its drawn radius
    };
    // The disk's brightness for the shader, from its inner edge out, worked out again when the spin changes
    void prepareDiskFlux(double shortfall);

    // Ray traces a black hole, or neutron stars when stars isn't null, round a spinning hole when spinning
    // isn't null. Only redraws when the view changes or the stars or the orbiter move. False if ray
    // tracing isn't available
    bool traceBlackHole(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame,
                        const BlackHoleLook& look, const emma::Vector3D& axis, const emma::Vector3D& eyeRs,
                        double distanceRs, const StarPicture* stars = nullptr,
                        const KerrPicture* spinning = nullptr);
    bool prepareRayTracing();
    // Loads the far sky image, the near stars and the sky shader, once. False if the sky can't be
    // drawn. The ray tracer needs a map even then, so it gets a black one
    bool prepareSky();
    // Paints the sky as seen from observerPc into bakedSky, if it has changed enough to show since
    // the last time
    void bakeSky(const emma::Vector3D& observerPc, const emma::Vector3D& centerPc, bool sunIsBody);
    // Paints the model's Milky Way as seen from observerPc into modelSky, if the camera has moved far
    // enough for it to change. True if it painted
    bool bakeModel(const emma::Vector3D& observerPc, const emma::Vector3D& centerPc);
    // Works out galaxyScale and photoMean from the sky image: the model's light scaled so that, from the
    // Sun, it matches the photographed band
    void calibrateModel(const sf::Image& image);
    // Loads ESA's face-on picture for the Milky Way's disk: the texture for the shader and a smaller
    // copy in linear light for the CPU's twin. False if it isn't there
    bool loadFace();
    // Sets the galaxy shader's uniforms that both its modes share
    void setGalaxyUniforms(const emma::Vector3D& fromCenter);
    // Draws the Milky Way straight onto the screen, one ray per pixel at half size, over the sky as
    // much as the far image has faded: sharp where the sky map would be blurred. Drawn again only when
    // the camera or the exposure changes
    void drawGalaxyView(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame, float brightness,
                        const emma::Vector3D& observerPc, const emma::Vector3D& centerPc);
    // The sky map both shaders read: the baked one, or black if there's none
    const sf::Texture& skyTexture() const;
    // A file in the textures folder, next to the program or in the working folder
    std::optional<std::filesystem::path> findTexture(const std::string& file) const;

    // A star within 100 pc, painted into the sky from wherever the camera is
    struct NearStar {
        int hip = 0;                      // its Hipparcos number; 0 for the Sun
        emma::Vector3D pc;                // Galactic, parsecs from the Sun
        double absMag = 0.0;              // absolute V
        float r = 1.f, g = 1.f, b = 1.f;  // its color, averaging 1
    };
    // How the sky image drew a star of magnitude v: its light and peak, as light, not 8-bit values
    struct StarLook {
        double v, light, peak;
    };
    StarLook lookFor(double magnitude) const;

    // A body's surface images from the textures folder (earth.jpg, earth_night.jpg, ...).
    // Loaded once, the first time they're needed
    struct Surface {
        bool tried = false;
        std::optional<sf::Texture> color, night, clouds, height, rings;
    };
    const Surface& surfaceFor(const std::string& name);
    std::optional<sf::Texture> loadTexture(const std::string& file, bool wraps);
    bool prepareSurfaceShader();
    // Draws a body's real surface. False if it can't, so the caller draws a plain disc
    bool drawSurface(sf::RenderTarget& target, const Camera& camera, const SceneFrame& frame, const emma::Body& body,
                     sf::Vector2f at, float radiusPx, const std::optional<emma::Vector3D>& sun, double julianDay);
    // A simple black hole without ray tracing: a black disc in a glowing ring
    void drawFlatBlackHole(sf::RenderTarget& target, sf::Vector2f at, float radius, double spinX, double spinY) const;

    sf::VertexArray lines{sf::PrimitiveType::Lines};
    std::vector<std::size_t> order;
    std::vector<std::size_t> drawn;
    std::vector<sf::Vector2f> screen;
    std::vector<float> radii;
    std::vector<double> depth;
    std::vector<char> visible;
    std::vector<double> sheetDips;  // the bent grid's dip at each of its points
    double sheetScale = 0.0;        // how much the dips are exaggerated

    enum class TraceState { Untried, Ready, Failed };
    TraceState traceState = TraceState::Untried;
    sf::Shader blackHoleShader;
    TraceState skyState = TraceState::Untried;
    sf::Shader skyShader;
    std::optional<sf::Texture> skyMap;   // a black map, for when there's no sky
    float skyBrightness = 1.f;           // the Sky slider, kept from drawStarfield for the ray tracer
    std::optional<sf::Texture> farSky;   // the sky image without the near stars
    std::vector<NearStar> nearStars;
    std::vector<StarLook> starLook;      // by magnitude, brightest first
    sf::Texture starSpot;                // one star's soft spot, drawn at each star's size and color
    sf::RenderTexture bakedSky;          // the sky from where the camera is, for both shaders
    bool bakeReady = false;              // bakedSky has its size
    bool bakedOnce = false;              // and has been painted
    emma::Vector3D bakedFrom;            // where it was painted from
    double bakedShare = -1.0;            // how much of the far image was in it
    bool bakedSunIsBody = false;
    double nearestPc = 1.0;              // the nearest star painted, last time
    sf::Clock sinceBake;
    // The Milky Way from the model (stage 3 of the sky by place)
    sf::Shader galaxyShader;
    bool modelReady = false;             // the shader loaded and modelSky has its size
    bool modelOnce = false;              // modelSky has been painted
    sf::RenderTexture modelSky;          // the model's Milky Way, smaller than the sky map: it's smooth
    emma::Vector3D modelFrom, modelCenter;  // where it was painted from, and the center it used
    double galaxyScale = 0.0;            // the model's light to the sky map's light, from the Sun's band
    double photoMean = 0.0;              // the sky image's mean light over the whole sky
    double modelExposure = 1.0;          // how far the exposure was turned down for the last painting
    sf::Texture faceTexture;             // ESA's face-on Milky Way
    emma::galaxymodel::FaceMap faceMap;  // the same, smaller and in linear light, for the CPU
    bool faceReady = false;
    sf::RenderTexture galaxyView;        // the Milky Way on the screen, at half size
    bool galaxyViewOnce = false;
    emma::Vector3D viewFrom, viewRight, viewUp, viewForward;  // what it was drawn for
    double viewScale = 0.0, viewFocal = 0.0;
    sf::Vector2f viewMiddle;
    sf::RenderTexture traced;            // the last ray-traced picture
    std::array<double, 25> traceKey{};   // the view it was drawn for
    std::array<float, 64> diskFluxTable{};  // the shader's uFlux
    double diskFluxShortfall = -1.0;     // the spin it was worked out for
    std::array<double, 24> motionKey{};  // where the neutron stars in it were, and how far they'd turned
    bool tracedOnce = false;
    float tracedScale = 0.f;             // its resolution, as a fraction of full size
    sf::Clock sinceChanged;

    std::filesystem::path assetFolder;
    std::map<std::string, Surface> surfaces;
    sf::Shader surfaceShader;
    TraceState surfaceState = TraceState::Untried;
};
