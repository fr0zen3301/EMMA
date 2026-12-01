#pragma once

// Named things on the background sky, for "Names on the sky". Each position is right ascension
// and declination (J2000), the way catalogs list them; galaxy::skyDirection turns it into a
// Galactic direction, the same rotation the sky image went through. Theory and decisions:
// personal/real-sky-draft.md
namespace skylabels {

// Right ascension in degrees, from hours, minutes and seconds
constexpr double ra(double h, double m, double s = 0.0) { return 15.0 * (h + m / 60.0 + s / 3600.0); }
// Declination in degrees. The sign comes separately, so a declination like -0 degrees 25'
// keeps its minus sign
constexpr double dec(int sign, double d, double m, double s = 0.0) { return sign * (d + m / 60.0 + s / 3600.0); }

struct Label {
    const char* name;
    double raDeg;
    double decDeg;
    bool spread;  // a cloud, nebula or cluster: the name goes under it. A star's goes beside it
};

inline constexpr Label LABELS[] = {
    // Galaxies. Sky & Telescope's Binocular Stargazing Catalogue, and the Messier list
    {"Large Magellanic Cloud", ra(5, 23, 34.5), dec(-1, 69, 45, 22), true},
    {"Small Magellanic Cloud", ra(0, 52, 44.8), dec(-1, 72, 49, 43), true},
    {"Andromeda Galaxy", ra(0, 42, 44.3), dec(+1, 41, 16, 9), true},

    // The brightest quasar, at magnitude 12.9 a point at the sky image's limit. WEBT's 3C 273 page
    {"3C 273", ra(12, 29, 6.698), dec(+1, 2, 3, 8.58), false},

    // Nebulae and clusters. Sky & Telescope (Carina, Omega Centauri), the Messier list (Lagoon,
    // Pleiades), Turn Left at Orion's nebula table (Orion), Astronomy magazine, February 2024 (Coalsack)
    {"Orion Nebula", ra(5, 35.3), dec(-1, 5, 25), true},
    {"Carina Nebula", ra(10, 45, 8.5), dec(-1, 59, 52, 4), true},
    {"Lagoon Nebula", ra(18, 3, 37), dec(-1, 24, 23, 12), true},
    {"Pleiades", ra(3, 47, 24), dec(+1, 24, 7, 0), true},
    {"Omega Centauri", ra(13, 26, 47.28), dec(-1, 47, 28, 46.1), true},
    {"Coalsack", ra(12, 50), dec(-1, 62, 30), true},

    // The ten brightest stars, and Polaris for finding north. sciencenotes.org's ten brightest
    // stars; Achernar from Hipparcos as given on its Wikipedia page; Betelgeuse from the British
    // Astronomical Association; Polaris from hemel.waarnemen.com's brightest stars
    {"Sirius", ra(6, 45, 8.9), dec(-1, 16, 42, 58), false},
    {"Canopus", ra(6, 23, 57.1), dec(-1, 52, 41, 45), false},
    {"Alpha Centauri", ra(14, 39, 35.9), dec(-1, 60, 50, 7), false},
    {"Arcturus", ra(14, 15, 39.7), dec(+1, 19, 10, 57), false},
    {"Vega", ra(18, 36, 56.3), dec(+1, 38, 47, 1), false},
    {"Capella", ra(5, 16, 41.4), dec(+1, 45, 59, 53), false},
    {"Rigel", ra(5, 14, 32.3), dec(-1, 8, 12, 6), false},
    {"Procyon", ra(7, 39, 18.1), dec(+1, 5, 13, 30), false},
    {"Achernar", ra(1, 37, 42.8), dec(-1, 57, 14, 12), false},
    {"Betelgeuse", ra(5, 55, 10.3), dec(+1, 7, 24, 25.5), false},
    {"Polaris", ra(2, 31, 49), dec(+1, 89, 15, 51), false},
};

}
