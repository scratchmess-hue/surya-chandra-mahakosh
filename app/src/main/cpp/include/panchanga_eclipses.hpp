#pragma once

#include "astro_types.hpp"
#include <vector>

namespace mahakosh {

// Topocentric Sunrise, Sunset, Moonrise, Moonset, Solar Noon
void compute_rise_set(
    double jd_ut_midnight_local,
    const ObserverLocation& loc,
    double& out_sunrise_jd,
    double& out_sunset_jd,
    double& out_solar_noon_jd,
    double& out_moonrise_jd,
    double& out_moonset_jd
);

// Brent's / Secant root-finder for Tithi, Nakshatra, Yoga, Karana transitions (<= 1s precision)
DailyPanchanga compute_daily_panchanga(
    int32_t greg_year,
    int32_t greg_month,
    int32_t greg_day,
    const ObserverLocation& loc,
    EphemerisMode mode = EphemerisMode::DRIK_GANITA,
    AyanamsaType ayanamsa = AyanamsaType::LAHIRI
);

// Local Solar & Lunar Eclipse solver around a given year
std::vector<EclipseEvent> find_eclipses_in_year(
    int32_t greg_year,
    const ObserverLocation& loc
);

} // namespace mahakosh
