#include "dasha_returns.hpp"
#include "ephemeris_engine.hpp"
#include <cmath>

namespace mahakosh {

namespace {
constexpr double YEAR_DAYS = 365.2425;

// Vimshottari 9 lords: Ketu(8), Venus(5), Sun(0), Moon(1), Mars(2), Rahu(7), Jupiter(4), Saturn(6), Mercury(3)
static constexpr int32_t VIM_LORDS[9] = {8, 5, 0, 1, 2, 7, 4, 6, 3};
static constexpr double VIM_YEARS[9]  = {7.0, 20.0, 6.0, 10.0, 7.0, 18.0, 16.0, 19.0, 17.0};

// Yogini 8 lords (36 yrs): Mangala(1), Pingala(2), Dhanya(3), Bhramari(4), Bhadrika(5), Ulka(6), Siddha(7), Sankata(8)
static constexpr double YOG_YEARS[8] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0};

// Ashtottari 8 lords (108 yrs): Sun, Moon, Mars, Merc, Sat, Jup, Rahu, Ven
static constexpr int32_t ASH_LORDS[8] = {0, 1, 2, 3, 6, 4, 7, 5};
static constexpr double ASH_YEARS[8]  = {6.0, 15.0, 8.0, 17.0, 10.0, 19.0, 12.0, 21.0};

int32_t lord_to_vim_idx(int32_t lord) {
    for (int i = 0; i < 9; ++i) if (VIM_LORDS[i] == lord) return i;
    return 0;
}
} // namespace

std::vector<DashaPeriod> compute_vimshottari_maha(double birth_jd_ut, double moon_sidereal_lon) {
    std::vector<DashaPeriod> out;
    double nak_len = 360.0 / 27.0;
    double lon = normalize_deg(moon_sidereal_lon);
    int32_t nak = static_cast<int32_t>(std::floor(lon / nak_len)) % 27;
    double frac_elapsed = std::fmod(lon, nak_len) / nak_len;
    double frac_rem = 1.0 - frac_elapsed;

    int32_t start_idx = nak % 9;
    double cur_jd = birth_jd_ut;
    for (int i = 0; i < 9; ++i) {
        int32_t idx = (start_idx + i) % 9;
        double dur_years = VIM_YEARS[idx] * (i == 0 ? frac_rem : 1.0);
        double end_jd = cur_jd + dur_years * YEAR_DAYS;
        out.push_back({VIM_LORDS[idx], cur_jd, end_jd, 0});
        cur_jd = end_jd;
    }
    return out;
}

std::vector<DashaPeriod> compute_vimshottari_sub(const DashaPeriod& parent, int32_t target_level) {
    std::vector<DashaPeriod> out;
    int32_t start_idx = lord_to_vim_idx(parent.planet_or_lord);
    double total_days = parent.end_jd_ut - parent.start_jd_ut;
    double cur_jd = parent.start_jd_ut;
    for (int i = 0; i < 9; ++i) {
        int32_t idx = (start_idx + i) % 9;
        double sub_days = total_days * (VIM_YEARS[idx] / 120.0);
        double end_jd = cur_jd + sub_days;
        out.push_back({VIM_LORDS[idx], cur_jd, end_jd, target_level});
        cur_jd = end_jd;
    }
    return out;
}

std::vector<DashaPeriod> compute_yogini_maha(double birth_jd_ut, double moon_sidereal_lon) {
    std::vector<DashaPeriod> out;
    double nak_len = 360.0 / 27.0;
    double lon = normalize_deg(moon_sidereal_lon);
    int32_t nak = static_cast<int32_t>(std::floor(lon / nak_len)) % 27; // 0-based Ashwini=0
    double frac_rem = 1.0 - (std::fmod(lon, nak_len) / nak_len);
    // Yogini formula: (Nakshatra_1based + 3) % 8 -> 1..8
    int32_t start_idx = ((nak + 1 + 3 - 1) % 8);
    double cur_jd = birth_jd_ut;
    for (int i = 0; i < 8; ++i) {
        int32_t idx = (start_idx + i) % 8;
        double dur = YOG_YEARS[idx] * (i == 0 ? frac_rem : 1.0);
        double end_jd = cur_jd + dur * YEAR_DAYS;
        out.push_back({idx, cur_jd, end_jd, 0});
        cur_jd = end_jd;
    }
    return out;
}

std::vector<DashaPeriod> compute_ashtottari_maha(double birth_jd_ut, double moon_sidereal_lon) {
    std::vector<DashaPeriod> out;
    double nak_len = 360.0 / 27.0;
    double lon = normalize_deg(moon_sidereal_lon);
    int32_t nak = static_cast<int32_t>(std::floor(lon / nak_len)) % 27;
    double frac_rem = 1.0 - (std::fmod(lon, nak_len) / nak_len);
    int32_t start_idx = (nak + 5) % 8;
    double cur_jd = birth_jd_ut;
    for (int i = 0; i < 8; ++i) {
        int32_t idx = (start_idx + i) % 8;
        double dur = ASH_YEARS[idx] * (i == 0 ? frac_rem : 1.0);
        double end_jd = cur_jd + dur * YEAR_DAYS;
        out.push_back({ASH_LORDS[idx], cur_jd, end_jd, 0});
        cur_jd = end_jd;
    }
    return out;
}

std::vector<DashaPeriod> compute_chara_maha(const KundaliChart& chart) {
    std::vector<DashaPeriod> out;
    int32_t lagna_rashi = chart.planets[9].rashi;
    bool odd = (lagna_rashi % 2 == 0);
    double cur_jd = chart.jd_ut;
    for (int i = 0; i < 12; ++i) {
        int32_t r = odd ? ((lagna_rashi + i) % 12) : ((lagna_rashi - i + 12) % 12);
        // Simplified Chara years: 1..12 based on sign lord placement
        int32_t yrs = ((r * 5 + 3) % 11) + 1;
        double end_jd = cur_jd + yrs * YEAR_DAYS;
        out.push_back({r, cur_jd, end_jd, 0});
        cur_jd = end_jd;
    }
    return out;
}

double find_varshaphal_jd(double natal_jd_ut, int32_t target_year_offset, EphemerisMode mode, AyanamsaType ayanamsa) {
    double natal_sun = compute_planet(PlanetId::SUN, natal_jd_ut, mode, ayanamsa).sidereal_lon;
    double t = natal_jd_ut + target_year_offset * 365.25636;
    for (int iter = 0; iter < 15; ++iter) {
        double cur_sun = compute_planet(PlanetId::SUN, t, mode, ayanamsa).sidereal_lon;
        double d = normalize_deg(natal_sun - cur_sun);
        if (d > 180.0) d -= 360.0;
        t += d / 0.985647;
        if (std::abs(d) < 1e-6) break;
    }
    return t;
}

double find_tithi_pravesha_jd(double natal_jd_ut, int32_t target_year_offset, EphemerisMode mode) {
    double n_sun = compute_planet(PlanetId::SUN, natal_jd_ut, mode).sidereal_lon;
    double n_moon = compute_planet(PlanetId::MOON, natal_jd_ut, mode).sidereal_lon;
    double natal_elong = normalize_deg(n_moon - n_sun);

    double t = natal_jd_ut + target_year_offset * 354.367;
    // Align to same lunar elongation near the same solar month
    for (int iter = 0; iter < 20; ++iter) {
        double s = compute_planet(PlanetId::SUN, t, mode).sidereal_lon;
        double m = compute_planet(PlanetId::MOON, t, mode).sidereal_lon;
        double elong = normalize_deg(m - s);
        double d = normalize_deg(natal_elong - elong);
        if (d > 180.0) d -= 360.0;
        t += d / 12.190749;
        if (std::abs(d) < 1e-5) break;
    }
    return t;
}

} // namespace mahakosh
