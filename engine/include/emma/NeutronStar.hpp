#pragma once
#include "emma/Constants.hpp"
#include "emma/Vector3D.hpp"
#include <cmath>

// Neutron star numbers, checked against their sources on 28 November 2026
namespace emma::neutronstar {

// Radius in km, the same for every mass. Analyses that combine NICER's pulsars with GW170817
// put a 1.4 Msun neutron star at about 12 to 12.5 km (Raaijmakers et al. 2021: 12.33; Miller et
// al. 2021: 12.45 +- 0.65). PSR J0437-4715 alone measures 11.36 (Choudhury et al. 2024)
constexpr double RADIUS_KM = 12.0;
constexpr double RADIUS_AU = RADIUS_KM / units::KM_PER_AU;

// The most mass a neutron star can hold up, in Msun. Above it, it collapses into a black hole.
// Combined analyses put it at 2.2 to 2.3 (Huth et al. 2022: 2.21; Fan et al. 2024: 2.25). The
// heaviest well-measured neutron star, PSR J0952-0607, has 2.35 +- 0.11 (Romani et al. 2025), about
// 2.28 without its fast spin (arXiv:2312.11937). EMMA uses the top of the range, so that star fits
constexpr double MAX_MASS = 2.3;

// The lightest precisely measured, the companion of PSR J0453+1559: 1.174 Msun (Martinez et al.
// 2015). It may be a white dwarf instead
constexpr double MIN_MASS = 1.17;

// The usual reference mass, close to PSR J0437-4715's 1.418. The Add tab starts here
constexpr double TYPICAL_MASS = 1.4;

// The light cylinder, in km: how far out turning with the star would mean moving at the speed
// of light, c P / 2 pi. About 47,700 km for each second of the spin period (arXiv:2610.15779)
constexpr double lightCylinderKm(double periodSeconds) {
    return units::SPEED_OF_LIGHT_KMS * periodSeconds / (2.0 * units::PI);
}

// How far from a magnetic pole the open field lines start, in radians: the edge of the polar
// cap, where sin(theta) = sqrt(R / R_LC) (arXiv:2404.15953)
inline double polarCapAngle(double radiusKm, double periodSeconds) {
    return std::asin(std::sqrt(radiusKm / lightCylinderKm(periodSeconds)));
}

// A point on a dipole field line, r = L sin^2(theta), relative to the star's center and in its
// radii. axis is the magnetic axis and across a direction at right angles to it, both of unit
// length. lambda is L in the star's radii, how far out the line crosses the magnetic equator.
// theta is the angle from the axis and phi the angle round it, starting from across
inline Vector3D fieldLinePoint(const Vector3D& axis, const Vector3D& across, double lambda, double theta, double phi) {
    const double r = lambda * std::sin(theta) * std::sin(theta);
    const Vector3D around = across * std::cos(phi) + axis.cross(across) * std::sin(phi);
    return around * (r * std::sin(theta)) + axis * (r * std::cos(theta));
}

// ---------------------------------------------------------------------------- Tides
// How far a companion stretches a neutron star (personal/neutron-star-tides-draft.md)

// A neutron star's compactness, C = G M / (R c^2), at EMMA's 12 km. 0.1723 at 1.4 Msun
constexpr double compactness(double massSolar) {
    return units::G * massSolar / (units::SPEED_OF_LIGHT * units::SPEED_OF_LIGHT) / RADIUS_AU;
}

// GW170817's tidal deformability for a 1.4 Msun neutron star: 190, with a 90% range of 70 to 580
// (Abbott et al. 2018, PRL 121, 161101). Lambda = (2/3) k2 C^-5
constexpr double TIDAL_DEFORMABILITY_14 = 190.0;

// The Love number k2 that gives that at EMMA's 12 km: 0.043. The same for every mass
constexpr double loveK2() {
    const double c = compactness(1.4);
    return 1.5 * TIDAL_DEFORMABILITY_14 * c * c * c * c * c;
}

// The two numbers that turn k2 into the surface's Love number h2 in general relativity, as
// functions of the compactness: h2 = Gamma1 + 2 Gamma2 k2 (Landry & Poisson 2014, eq. 1.2 with
// l = 2). Both go to 1 as C goes to 0, Newton's h2 = 1 + 2 k2. In NeutronStar.cpp
double surfaceGamma1(double c);
double surfaceGamma2(double c);

// The surface's Love number h2 for a neutron star of this mass. About 0.71 at 1.46 Msun
inline double surfaceLove(double massSolar) {
    const double c = compactness(massSolar);
    return surfaceGamma1(c) + 2.0 * surfaceGamma2(c) * loveK2();
}

// How much a companion of otherMass at distance (AU) stretches a neutron star of mass: its surface
// is R (1 + stretch P2(cos theta)), theta measured from the line to the companion. 1 + stretch is
// its long radius toward the companion, 1 - stretch / 2 its short one across
inline double tidalStretch(double massSolar, double otherMassSolar, double distanceAU) {
    if (massSolar <= 0.0 || distanceAU <= 0.0) return 0.0;
    const double s = RADIUS_AU / distanceAU;
    return surfaceLove(massSolar) * (otherMassSolar / massSolar) * s * s * s;
}

// How far apart two neutron stars' centers are when their stretched surfaces touch, in AU:
// d = R (2 + e1 + e2), with the stretches e1 and e2 depending on d itself. About 25.8 km for
// GW170817's 1.46 and 1.27 Msun, against 24 km for two round stars
inline double contactDistanceAU(double massA, double massB) {
    // The stretches go as 1/d^3, so this settles in a few rounds
    double d = 2.0 * RADIUS_AU;
    for (int i = 0; i < 30; ++i)
        d = RADIUS_AU * (2.0 + tidalStretch(massA, massB, d) + tidalStretch(massB, massA, d));
    return d;
}

// Neutron stars reach no further than this many radii, however stretched, for the quick check
// that skips pairs far apart along x before the exact one
constexpr double TIDAL_REACH = 1.5;

}
