#pragma once
#include "emma/Constants.hpp"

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

}
