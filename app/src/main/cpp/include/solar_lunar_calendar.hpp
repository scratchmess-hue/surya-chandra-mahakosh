#pragma once

#include "astro_types.hpp"

namespace mahakosh {

// Hybrid Bikram Sambat (NPBS 1900-2100 BS verified table + exact Mesha Sankranti solver)
BsDate jd_to_bs(double jd_ut, double tz_offset_hours = 5.75, EphemerisMode mode = EphemerisMode::DRIK_GANITA);
double bs_to_jd(int32_t bs_year, int32_t bs_month, int32_t bs_day, double tz_offset_hours = 5.75, EphemerisMode mode = EphemerisMode::DRIK_GANITA);

// Exact Solar Sankranti solver (Brent's method to <= 1 sec)
double find_sankranti_jd(int32_t rashi_index, double approx_jd_ut, EphemerisMode mode = EphemerisMode::DRIK_GANITA);

// Authentic Nepal Sambat (Amanta Lunar, Epoch 20 Oct 879 CE, Kachhala..Kaula, Thwa/Ga, Anala/Nhanla)
// plus Solar Nepal Sambat (NSSC) and Shaka Sambat (Purnimanta & Amanta) with Adhika/Kshaya Masa detection
void compute_lunar_calendars(
    double jd_ut,
    const ObserverLocation& loc,
    EphemerisMode mode,
    NepalSambatDate& out_ns_lunar,
    int32_t& out_ns_solar_year,
    int32_t& out_ns_solar_month,
    int32_t& out_ns_solar_day,
    ShakaDate& out_shaka
);

} // namespace mahakosh
