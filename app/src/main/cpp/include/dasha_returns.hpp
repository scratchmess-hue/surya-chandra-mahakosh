#pragma once

#include "astro_types.hpp"
#include <vector>

namespace mahakosh {

// Vimshottari Dasha (120 yrs, up to 5 levels)
std::vector<DashaPeriod> compute_vimshottari_maha(double birth_jd_ut, double moon_sidereal_lon);
std::vector<DashaPeriod> compute_vimshottari_sub(const DashaPeriod& parent, int32_t target_level);

// Yogini Dasha (36 yrs - Nepali Cheena standard)
std::vector<DashaPeriod> compute_yogini_maha(double birth_jd_ut, double moon_sidereal_lon);

// Ashtottari Dasha (108 yrs) & Chara Dasha (Jaimini)
std::vector<DashaPeriod> compute_ashtottari_maha(double birth_jd_ut, double moon_sidereal_lon);
std::vector<DashaPeriod> compute_chara_maha(const KundaliChart& chart);

// Solar Return (Varshaphal) & Lunar Return (Tithi Pravesha)
double find_varshaphal_jd(double natal_jd_ut, int32_t target_year_offset, EphemerisMode mode = EphemerisMode::DRIK_GANITA, AyanamsaType ayanamsa = AyanamsaType::LAHIRI);
double find_tithi_pravesha_jd(double natal_jd_ut, int32_t target_year_offset, EphemerisMode mode = EphemerisMode::DRIK_GANITA);

} // namespace mahakosh
