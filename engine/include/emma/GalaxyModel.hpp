#pragma once
#include "emma/Constants.hpp"
#include "emma/Galaxy.hpp"
#include "emma/Vector3D.hpp"
#include <cmath>
#include <vector>

// The Milky Way as smooth densities of stars, gas and dust, for painting the sky from anywhere in it.
// Away from the Sun no measured 3D map of the Galaxy exists (dust hides the center and the far side),
// so this is a published model, the same in every direction. Parsecs and solar masses throughout.
// See docs/galaxy-model.md
namespace emma::galaxymodel {

// ---------------------------------------------------------------------------- Where a point is

// Galactocentric cylinder coordinates: R from the Galaxy's axis, z above its plane, in parsecs
struct Place {
    double R = 0.0;
    double z = 0.0;
};

// Where the Galactic center is by default: R0 toward Galactic +x, in parsecs from the Sun
inline Vector3D defaultCenterPc() { return Vector3D(galaxy::R0_KPC * 1000.0, 0.0, 0.0); }

// A point given in EMMA's Galactic frame (x toward the Galactic center, z toward the north Galactic
// pole), in parsecs from the Sun, with the Galactic center at centerPc in the same frame. The Sun sits
// in the plane
inline Place placeAround(const Vector3D& fromSunPc, const Vector3D& centerPc) {
    const Vector3D d = fromSunPc - centerPc;
    return Place{std::sqrt(d.x * d.x + d.y * d.y), d.z};
}
inline Place placeOf(const Vector3D& fromSunPc) { return placeAround(fromSunPc, defaultCenterPc()); }

// ---------------------------------------------------------------------------- Stars

// McMillan (2017), MNRAS 465, 76, the best-fitting model (Table 3): an axisymmetric bulge and
// two exponential stellar disks. Its bulge stands in for the real, barred one
constexpr double BULGE_RHO0 = 98.4;     // Msun/pc^3
constexpr double BULGE_R0 = 75.0;       // pc
constexpr double BULGE_RCUT = 2100.0;   // pc
constexpr double BULGE_ALPHA = 1.8;
constexpr double BULGE_Q = 0.5;         // axis ratio, flattened toward the plane
constexpr double THIN_SIGMA0 = 896.0;   // Msun/pc^2, at the center
constexpr double THIN_RD = 2500.0;      // pc, scale length
constexpr double THIN_ZD = 300.0;       // pc, scale height
constexpr double THICK_SIGMA0 = 183.0;
constexpr double THICK_RD = 3020.0;
constexpr double THICK_ZD = 900.0;

// The nuclear star cluster round Sgr A*: Schoedel et al. (2014), A&A 566, A47. A Sersic profile
// of index 2 seen in projection, flattened 0.71 toward the plane, of 2.5e7 Msun
constexpr double NSC_MASS = 2.5e7;      // Msun
constexpr double NSC_RE = 4.2;          // pc, half its light within this, seen in projection
constexpr double NSC_Q = 0.71;
constexpr double NSC_N = 2.0;

// rho_b = rho0 / (1 + m/r0)^alpha exp(-(m/rcut)^2), with m = sqrt(R^2 + (z/q)^2)
inline double bulgeDensity(double R, double z) {
    const double zq = z / BULGE_Q;
    const double m = std::sqrt(R * R + zq * zq);
    const double cut = m / BULGE_RCUT;
    return BULGE_RHO0 / std::pow(1.0 + m / BULGE_R0, BULGE_ALPHA) * std::exp(-cut * cut);
}

// rho_d = Sigma0 / (2 zd) exp(-|z|/zd - R/Rd)
inline double exponentialDisk(double R, double z, double sigma0, double rd, double zd) {
    return sigma0 / (2.0 * zd) * std::exp(-std::abs(z) / zd - R / rd);
}
inline double thinDiskDensity(double R, double z) { return exponentialDisk(R, z, THIN_SIGMA0, THIN_RD, THIN_ZD); }
inline double thickDiskDensity(double R, double z) { return exponentialDisk(R, z, THICK_SIGMA0, THICK_RD, THICK_ZD); }

// The density that, seen in projection, is a Sersic profile of index n: Prugniel & Simien (1997),
// rho = rho0 (m/Re)^-p exp(-b (m/Re)^(1/n)), with b from Ciotti & Bertin (1999) and p from
// Lima Neto, Gerbal & Marquez (1999)
inline double sersicB(double n) { return 2.0 * n - 1.0 / 3.0 + 4.0 / (405.0 * n) + 46.0 / (25515.0 * n * n); }
inline double sersicP(double n) { return 1.0 - 0.6097 / n + 0.05563 / (n * n); }
// Its density in the middle for a total mass, on a spheroid flattened by q: the mass of
// 4 pi q rho0 Re^3 n b^(n(p-3)) Gamma(n(3-p)), the Prugniel-Simien integral
inline double sersicRho0(double mass, double re, double n, double q) {
    const double b = sersicB(n), p = sersicP(n);
    return mass / (4.0 * units::PI * q * re * re * re * n * std::pow(b, n * (p - 3.0)) * std::tgamma(n * (3.0 - p)));
}
inline double sersicDensity(double m, double rho0, double re, double n) {
    if (m <= 0.0) m = 1e-6 * re;  // the middle is a cusp: m^-p, finite in mass
    const double x = m / re;
    return rho0 * std::pow(x, -sersicP(n)) * std::exp(-sersicB(n) * std::pow(x, 1.0 / n));
}
inline double nscDensity(double R, double z) {
    static const double rho0 = sersicRho0(NSC_MASS, NSC_RE, NSC_N, NSC_Q);
    const double zq = z / NSC_Q;
    return sersicDensity(std::sqrt(R * R + zq * zq), rho0, NSC_RE, NSC_N);
}

struct Stars {
    double bulge = 0.0, thin = 0.0, thick = 0.0, nsc = 0.0;  // Msun/pc^3
    double total() const { return bulge + thin + thick + nsc; }
};
inline Stars starsAt(const Place& p) {
    return Stars{bulgeDensity(p.R, p.z), thinDiskDensity(p.R, p.z), thickDiskDensity(p.R, p.z), nscDensity(p.R, p.z)};
}

// ---------------------------------------------------------------------------- Gas and dust

// McMillan (2017), Table 1: the atomic (HI) and molecular (H2) gas disks, helium and metals included,
// rho = Sigma0 / (4 zd) exp(-Rm/R - R/Rd) sech^2(z / 2zd): a hole in the middle, of scale Rm
constexpr double HI_SIGMA0 = 53.1, HI_RD = 7000.0, HI_RM = 4000.0, HI_ZD = 85.0;
constexpr double H2_SIGMA0 = 2180.0, H2_RD = 1500.0, H2_RM = 12000.0, H2_ZD = 45.0;

inline double gasDisk(double R, double z, double sigma0, double rd, double rm, double zd) {
    if (R <= 0.0) return 0.0;
    const double s = 1.0 / std::cosh(z / (2.0 * zd));
    return sigma0 / (4.0 * zd) * std::exp(-rm / R - R / rd) * s * s;
}
inline double atomicGasDensity(double R, double z) { return gasDisk(R, z, HI_SIGMA0, HI_RD, HI_RM, HI_ZD); }
inline double molecularGasDensity(double R, double z) { return gasDisk(R, z, H2_SIGMA0, H2_RD, H2_RM, H2_ZD); }
inline double gasDensity(const Place& p) { return atomicGasDensity(p.R, p.z) + molecularGasDensity(p.R, p.z); }

// Dust follows the gas. Gas of 1 Msun/pc^3 holds this many hydrogen atoms per cm^3: the Sun's mass
// over a cubic parsec, over hydrogen's mass, over 1.4, the gas mass that comes with each hydrogen
// atom once helium and metals are counted (Draine 2011)
constexpr double SUN_MASS_G = 1.98841e33;                 // IAU 2015 nominal GM over CODATA 2018 G
constexpr double HYDROGEN_MASS_G = 1.6735575e-24;          // CODATA 2018
constexpr double MASS_PER_HYDROGEN = 1.4;
constexpr double PARSEC_CM = units::AU_PER_PARSEC * units::KM_PER_AU * 1e5;
constexpr double HYDROGEN_PER_CM3 = SUN_MASS_G / (PARSEC_CM * PARSEC_CM * PARSEC_CM) / HYDROGEN_MASS_G / MASS_PER_HYDROGEN;
// Visual extinction per hydrogen atom in the line of sight, mag cm^2: Bohlin, Savage & Drake (1978)
// give N_H / E(B-V) = 5.8e21 cm^-2 mag^-1, and A_V = 3.1 E(B-V) for the diffuse ISM (Cardelli et al. 1989)
constexpr double AV_PER_HYDROGEN = 3.1 / 5.8e21;

// How much dust dims visible light along each parsec at a point, in magnitudes
inline double extinctionPerPc(const Place& p) {
    return gasDensity(p) * HYDROGEN_PER_CM3 * PARSEC_CM * AV_PER_HYDROGEN;
}

// ---------------------------------------------------------------------------- The sky it makes

// What color each part's light is, as R, G, B. Drawing choices: old stars (the bulge, the thick disk, the
// nuclear cluster) orange-white, the thin disk, where young blue stars are mixed in, whiter
constexpr double OLD_COLOR[3] = {1.0, 0.82, 0.62};
constexpr double DISK_COLOR[3] = {0.95, 0.93, 1.0};
// How strongly dust dims red, green and blue light, as a share of how it dims V: Cardelli, Clayton &
// Mathis (1989) with R_V = 3.1 at the R, V and B bands, 0.751, 1 and 1 + 1/3.1
constexpr double EXTINCTION_RGB[3] = {0.751, 1.0, 1.0 + 1.0 / 3.1};

// How the line of sight is stepped through the Galaxy. Each step is the shortest of: a share of the
// distance to the center, so the bulge's and the nuclear cluster's cusps are followed down to the AU;
// a share of the height above the plane over how steeply the line crosses it, so the thin disk and the
// dust layers are never stepped over; enough to dim the light by a quarter of a magnitude; and 2 kpc.
// The first version stepped by a fixed factor from the camera out to 60 kpc, which from outside the
// Galaxy stepped right over its thin layers in kiloparsec strides and drew them as false stripes.
// The shader uses the same
constexpr int SKY_MAX_STEPS = 1024;
constexpr double SKY_CENTER_SHARE = 0.1;
constexpr double SKY_MIN_STEP_PC = 1e-4;     // about 20 AU
constexpr double SKY_PLANE_SHARE = 0.25;
constexpr double SKY_PLANE_SOFT_PC = 100.0;  // added to the height, so the step stays finite in the plane
constexpr double SKY_DUST_PER_STEP = 0.25;   // magnitudes of A_V
constexpr double SKY_MAX_STEP_PC = 2000.0;
// The line stops once it's past the Galaxy's edge and heading out, or this far from the camera
constexpr double SKY_OUTER_R_PC = 40000.0;
constexpr double SKY_OUTER_Z_PC = 15000.0;
constexpr double SKY_FAR_PC = 3e5;

// ---------------------------------------------------------------------------- ESA's face-on picture

// The disk's light and color seen from above come from ESA's January 2025 face-on impression of the
// Milky Way, based on Gaia data (credit ESA/Gaia/DPAC, Stefan Payne-Wardenaar, CC BY-SA 3.0 IGO), in
// textures/milky_way_face_on.jpg: its arms, bar, dust lanes and star clusters, which no model or
// measurement gives. It's seen from the north Galactic pole with the center in the middle and the Sun
// straight below it, and spans 39.8 kpc, read off ESA's labelled version's distance rings
constexpr double FACE_PC_ACROSS = 39800.0;
// The picture has no thickness, so its light is spread above and below the plane, as exp(-|z|/h) / 2h:
// McMillan's thin disk's 300 pc, thickening toward the middle where the bulge puffs up, to 800 pc at
// the center over about a kiloparsec. A drawing choice: the picture can't say how thick its parts are
constexpr double FACE_DISK_ZD = 300.0;
constexpr double FACE_BULGE_ZD = 500.0;
constexpr double FACE_BULGE_RD = 1000.0;
inline double faceScaleHeight(double R) { return FACE_DISK_ZD + FACE_BULGE_ZD * std::exp(-R / FACE_BULGE_RD); }
// The picture's light is scaled so it adds up to McMillan's stars (Table 3: 5.43e10 Msun), the same units
// as the model's, so the nuclear cluster, which is too small to show in it, keeps its share
constexpr double FACE_TOTAL = 5.43e10;

// A copy of the picture: size x size texels, linear R, G, B each, row 0 the picture's top (the side
// away from the Sun), and how much light one unit of it is per pc^2
struct FaceMap {
    int size = 0;
    std::vector<float> light;
    double perUnit = 0.0;
};

// Sets perUnit so the whole picture adds up to FACE_TOTAL
inline void normalizeFace(FaceMap& face) {
    double sum = 0.0;
    for (std::size_t k = 0; k + 2 < face.light.size(); k += 3)
        sum += (face.light[k] + face.light[k + 1] + face.light[k + 2]) / 3.0;
    const double texel = FACE_PC_ACROSS / face.size;
    face.perUnit = sum > 0.0 ? FACE_TOTAL / (sum * texel * texel) : 0.0;
}

// The picture's light per pc^2 at a point of the plane, from the center (Galactic, pc), in out[3]; zero
// off the picture. Up the picture is toward the center from the Sun, Galactic +x; left is +y, the way
// the Sun moves
inline void faceAt(const FaceMap& face, double x, double y, double out[3]) {
    out[0] = out[1] = out[2] = 0.0;
    const double u = 0.5 - y / FACE_PC_ACROSS, v = 0.5 - x / FACE_PC_ACROSS;
    if (face.size <= 0 || u < 0.0 || u >= 1.0 || v < 0.0 || v >= 1.0) return;
    const std::size_t i = static_cast<std::size_t>(u * face.size), j = static_cast<std::size_t>(v * face.size);
    const float* p = &face.light[(j * static_cast<std::size_t>(face.size) + i) * 3];
    for (int c = 0; c < 3; ++c) out[c] = p[c] * face.perUnit;
}

struct SkyLight {
    double r = 0.0, g = 0.0, b = 0.0;  // the stars' mass along the line, Msun/pc^2, as light, dimmed by dust
    double extinction = 0.0;           // the dust's whole A_V along the line, magnitudes
    double mean() const { return (r + g + b) / 3.0; }
};

// The light reaching an observer at observerPc from the direction dir (unit length), with the Galactic
// center at centerPc, all Galactic and in parsecs from the Sun. Each step adds its stars' mass, as light
// in each part's color, dimmed in each color by the dust between it and the observer. With face, the
// bulge and disks' light comes from ESA's picture instead, spread above and below the plane
inline SkyLight skyLight(const Vector3D& observerPc, const Vector3D& dir, const Vector3D& centerPc,
                         const FaceMap* face = nullptr) {
    SkyLight out;
    Vector3D q = observerPc - centerPc;  // where the line has got to, from the center
    double s = 0.0, tau = 0.0;
    for (int k = 0; k < SKY_MAX_STEPS; ++k) {
        const double R = std::sqrt(q.x * q.x + q.y * q.y);
        const bool leaving = (R > SKY_OUTER_R_PC && q.x * dir.x + q.y * dir.y > 0.0) ||
                             (std::abs(q.z) > SKY_OUTER_Z_PC && q.z * dir.z > 0.0);
        if (leaving || s > SKY_FAR_PC) break;

        double ds = std::min(SKY_CENTER_SHARE * q.magnitude() + SKY_MIN_STEP_PC, SKY_MAX_STEP_PC);
        ds = std::min(ds, SKY_PLANE_SHARE * (std::abs(q.z) + SKY_PLANE_SOFT_PC) / std::max(std::abs(dir.z), 1e-9));
        const double dustHere = extinctionPerPc(Place{R, q.z});
        if (dustHere > 0.0) ds = std::min(ds, SKY_DUST_PER_STEP / dustHere);

        const Vector3D mid = q + dir * (0.5 * ds);
        const Place p{std::sqrt(mid.x * mid.x + mid.y * mid.y), mid.z};
        const Stars st = starsAt(p);
        const double dust = extinctionPerPc(p) * ds;
        const double seen = tau + 0.5 * dust;  // this step's own dust dims half of it, on average
        double emitted[3];
        if (face) {
            faceAt(*face, mid.x, mid.y, emitted);
            const double h = faceScaleHeight(p.R);
            const double spread = std::exp(-std::abs(p.z) / h) / (2.0 * h);
            for (int c = 0; c < 3; ++c) emitted[c] = (emitted[c] * spread + st.nsc * OLD_COLOR[c]) * ds;
        } else {
            const double old = (st.bulge + st.thick + st.nsc) * ds, young = st.thin * ds;
            for (int c = 0; c < 3; ++c) emitted[c] = old * OLD_COLOR[c] + young * DISK_COLOR[c];
        }
        double* channel[3] = {&out.r, &out.g, &out.b};
        for (int c = 0; c < 3; ++c) *channel[c] += emitted[c] * std::pow(10.0, -0.4 * seen * EXTINCTION_RGB[c]);
        tau += dust;
        q = q + dir * ds;
        s += ds;
    }
    out.extinction = tau;
    return out;
}

} // namespace emma::galaxymodel
