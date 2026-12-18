#pragma once

#include "astro_types.hpp"

namespace mahakosh {

// Timekeeping utilities (Gregorian <-> Julian Day UT1/TT, ΔT polynomial, Sidereal Time)
double gregorian_to_jd(int32_t year, int32_t month, int32_t day, double ut_hours = 0.0);
void jd_to_gregorian(double jd_ut, int32_t& year, int32_t& month, int32_t& day, double& ut_hours);
double delta_t_seconds(double jd_ut);
double jd_ut_to_tt(double jd_ut);
double gmst_degrees(double jd_ut);
double gast_degrees(double jd_ut);
double true_obliquity_deg(double jd_tt);
void nutation_iau2000b(double jd_tt, double& dpsi_deg, double& deps_deg);
double normalize_deg(double deg);

// Ayanamsa (Lahiri Chitrapaksha default + True Citra, KP, Raman, Yukteswar, Fagan-Bradley)
double compute_ayanamsa(double jd_ut, AyanamsaType type = AyanamsaType::LAHIRI);

// Dual Ephemeris Engines:
// 1. Drik Ganita: High-precision VSOP87/ELP2000-82B + IAU2000B Nutation + ΔT
// 2. Surya Siddhanta: Classical Kali Ahargana mean motions + Manda & Shighra epicycles
PlanetPosition compute_planet(
    PlanetId id,
    double jd_ut,
    EphemerisMode mode = EphemerisMode::DRIK_GANITA,
    AyanamsaType ayanamsa = AyanamsaType::LAHIRI
);

std::array<PlanetPosition, 9> compute_all_grahas(
    double jd_ut,
    EphemerisMode mode = EphemerisMode::DRIK_GANITA,
    AyanamsaType ayanamsa = AyanamsaType::LAHIRI
);

// Exact Ascendant (Lagna) & House Cusps
double compute_lagna_sidereal(
    double jd_ut,
    const ObserverLocation& loc,
    EphemerisMode mode = EphemerisMode::DRIK_GANITA,
    AyanamsaType ayanamsa = AyanamsaType::LAHIRI
);

std::array<double, 12> compute_house_cusps(
    double jd_ut,
    const ObserverLocation& loc,
    HouseSystem system,
    EphemerisMode mode = EphemerisMode::DRIK_GANITA,
    AyanamsaType ayanamsa = AyanamsaType::LAHIRI
);

} // namespace mahakosh
