#pragma once
#include "emma/Constants.hpp"
#include "emma/Vector3D.hpp"
#include <cmath>

// Quasars: supermassive black holes swallowing gas fast enough to outshine their galaxies, some
// firing a jet at nearly the speed of light. The jet's beaming, its faster-than-light look, the
// Eddington limit, and the measured numbers for 3C 273. Theory in docs/quasars.md
namespace emma::quasar {

// ---------------------------------------------------------------------------- 3C 273

inline constexpr const char* NAME = "3C 273";

// The black hole's mass, from the gas GRAVITY saw orbiting it (GRAVITY Collaboration 2018, Nature
// 563, 657). That fit assumed the distance below, so the two belong together, like the S-stars'
constexpr double MASS = 2.6e8;          // Msun
constexpr double DISTANCE_PC = 5.5e8;   // 550 Mpc, the angular-size distance the fit used
constexpr double REDSHIFT = 0.158339;   // WEBT's 3C 273 page

// Where it is on the sky (WEBT's 3C 273 page): 12h 29m 06.698s, +02 03' 08.58"
constexpr double RA_DEG = 15.0 * (12.0 + 29.0 / 60.0 + 6.698 / 3600.0);
constexpr double DEC_DEG = 2.0 + 3.0 / 60.0 + 8.58 / 3600.0;
constexpr double V_MAGNITUDE = 12.9;    // how bright it looks (Courvoisier 1998)

// The broad-line region: gas clouds orbiting the hole in a thick disk (GRAVITY 2018). Its axis is
// 12 degrees from our line of sight, and lines up with the radio jet
constexpr double INCLINATION_DEG = 12.0;
constexpr double BLR_RADIUS_LIGHT_DAYS = 145.0;  // the clouds' mean distance from the hole
constexpr double BLR_INNER_FRACTION = 0.23;      // the innermost clouds, as a share of that
constexpr double BLR_HALF_OPENING_DEG = 45.0;    // how far above and below the disk they orbit

// The jet. Its position angle on the sky, measured from north through east (GRAVITY 2018); its
// Lorentz factor (Zhang et al. 2019, ApJ 876, 49); and the spectral index of its light, which
// falls as frequency^-0.8 (Courvoisier 1998, A&A Rev. 9, 1)
constexpr double JET_PA_DEG = 222.0;
constexpr double JET_LORENTZ = 11.0;
constexpr double JET_SPECTRAL_INDEX = 0.8;

// Its light at 5100 angstroms, lambda L_lambda: 8.43e45 erg/s (Zhang et al. 2019)
constexpr double L5100_W = 8.43e38;

// ---------------------------------------------------------------------------- Constants

constexpr double GM_SUN_SI = 1.3271244e20;                     // m^3/s^2, IAU 2015 nominal
constexpr double PROTON_MASS_KG = 1.67262192369e-27;           // CODATA 2018
constexpr double THOMSON_CROSS_SECTION_M2 = 6.6524587321e-29;  // CODATA 2018
constexpr double SPEED_OF_LIGHT_SI = 299792458.0;              // m/s, exact
constexpr double SOLAR_LUMINOSITY_W = 3.828e26;                // IAU 2015 nominal

// A light-day in AU: light's speed in AU per day, times one day
constexpr double AU_PER_LIGHT_DAY = units::SPEED_OF_LIGHT;

// ---------------------------------------------------------------------------- Jets

// The speed, as a fraction of c, of something with Lorentz factor gamma = 1 / sqrt(1 - beta^2)
inline double speedFromLorentz(double gamma) { return std::sqrt(1.0 - 1.0 / (gamma * gamma)); }

// The Doppler factor of something moving with Lorentz factor gamma at an angle (radians) to the
// line toward us: delta = 1 / (gamma (1 - beta cos angle)). Frequencies arrive multiplied by it
inline double dopplerFactor(double gamma, double angle) {
    return 1.0 / (gamma * (1.0 - speedFromLorentz(gamma) * std::cos(angle)));
}

// How fast it seems to move across the sky, in units of c: beta sin angle / (1 - beta cos angle).
// Above 1 for a fast jet pointed near us. The light from later on has less far to come, so its
// path across the sky is squeezed into a shorter time (Rees 1966)
inline double apparentSpeed(double gamma, double angle) {
    const double beta = speedFromLorentz(gamma);
    return beta * std::sin(angle) / (1.0 - beta * std::cos(angle));
}

// How many times brighter a steady jet looks than an identical one pointing the other way:
// ((1 + beta cos angle) / (1 - beta cos angle))^(2 + alpha), with alpha the spectral index
// (Courvoisier 1998, after Lind & Blandford 1985)
inline double jetToCounterjet(double gamma, double angle, double alpha) {
    const double b = speedFromLorentz(gamma) * std::cos(angle);
    return std::pow((1.0 + b) / (1.0 - b), 2.0 + alpha);
}

// ---------------------------------------------------------------------------- The Eddington limit

// The brightest something of this mass (Msun) can shine before its light pushes infalling gas
// away faster than gravity pulls it in: 4 pi G M m_p c / sigma_T, in watts. Light pushes on the
// electrons, and gravity pulls on the protons they drag along
inline double eddingtonLuminosityW(double massSolar) {
    return 4.0 * units::PI * GM_SUN_SI * massSolar * PROTON_MASS_KG * SPEED_OF_LIGHT_SI / THOMSON_CROSS_SECTION_M2;
}

// ---------------------------------------------------------------------------- The drift of quasars
// An observer whose velocity changes sees the aberration of every distant source change with it, so the
// sources seem to move across the sky, all toward the direction of the acceleration. For the Sun, pulled
// round the Galaxy, that's toward the Galactic center. Theory in docs/quasar-drift.md

constexpr double MICROARCSECOND = units::PI / (180.0 * 3600.0 * 1e6);           // radians
constexpr double SECONDS_PER_YEAR = units::SECONDS_PER_DAY * units::DAYS_PER_YEAR;  // Julian

// The fastest any source drifts for an observer accelerating at accelerationSI (m/s^2), in microarcseconds a
// year: a / c, turned from radians a second. 1 microarcsecond a year is 4.60566e-11 m/s^2
inline double driftRate(double accelerationSI) {
    return accelerationSI / SPEED_OF_LIGHT_SI * SECONDS_PER_YEAR / MICROARCSECOND;
}

// How a source in direction u (unit length) drifts when the observer accelerates along g, with g as long as
// the fastest drift: g - (g . u) u. It lies across the line of sight and leans toward g. It's 0 for a source
// straight along g or straight opposite, and |g| for one at 90 degrees
inline Vector3D drift(const Vector3D& g, const Vector3D& u) {
    return g - u * g.dot(u);
}

// What Gaia measured from its quasars, in microarcseconds a year. Gaia DR4, from 2,827,696 quasars: 5.83 +- 0.14,
// an acceleration of (2.69 +- 0.06) x 10^-10 m/s^2 toward right ascension 268.5 +- 2.3 and declination
// -32.2 +- 1.6 degrees (Gaia Collaboration, Klioner et al. 2026, arXiv 2612.06165). Gaia EDR3: 5.05 +- 0.35
// (Gaia Collaboration, Klioner et al. 2021, A&A 649, A9)
constexpr double DR4_DRIFT = 5.83;
constexpr double DR4_DRIFT_ERROR = 0.14;
constexpr double DR4_ACCELERATION = 2.69e-10;  // m/s^2
constexpr double DR4_APEX_RA_DEG = 268.5;
constexpr double DR4_APEX_DEC_DEG = -32.2;
constexpr double EDR3_DRIFT = 5.05;
constexpr double EDR3_DRIFT_ERROR = 0.35;

}
