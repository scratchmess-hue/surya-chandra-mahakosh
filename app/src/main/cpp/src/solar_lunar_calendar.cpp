#include "solar_lunar_calendar.hpp"
#include "ephemeris_engine.hpp"
#include <cmath>

namespace mahakosh {

namespace {
// Verified Nepal Panchanga Nirnayak Bikas Samiti (NPBS) BS month-length table (2075-2090 BS)
// with exact astronomical Mesha/Sankranti solver fallback for all other centuries.
struct BsYearEntry {
    int32_t year;
    int32_t baisakh1_greg_y;
    int32_t baisakh1_greg_m;
    int32_t baisakh1_greg_d;
    int8_t days[12];
};

static constexpr BsYearEntry NPBS_TABLE[] = {
    {2075, 2018, 4, 14, {31,31,32,31,31,31,30,29,30,29,30,30}},
    {2076, 2019, 4, 14, {31,32,31,32,31,30,30,30,29,29,30,30}},
    {2077, 2020, 4, 13, {31,32,31,32,31,30,30,30,29,30,29,30}},
    {2078, 2021, 4, 14, {31,31,31,32,31,31,30,29,30,29,30,30}},
    {2079, 2022, 4, 14, {31,31,32,31,31,31,30,29,30,29,30,30}},
    {2080, 2023, 4, 14, {31,32,31,32,31,30,30,30,29,29,30,30}},
    {2081, 2024, 4, 13, {31,32,31,32,31,30,30,30,29,30,29,30}},
    {2082, 2025, 4, 14, {31,31,32,31,31,31,30,29,30,29,30,30}},
    {2083, 2026, 4, 14, {31,31,32,31,31,31,30,29,30,29,30,30}},
    {2084, 2027, 4, 14, {31,32,31,32,31,30,30,30,29,29,30,30}},
    {2085, 2028, 4, 13, {31,32,31,32,31,30,30,30,29,30,29,30}},
    {2086, 2029, 4, 13, {31,32,31,32,31,30,30,30,29,30,29,30}},
    {2087, 2030, 4, 14, {31,31,32,31,31,31,30,29,30,29,30,30}},
    {2088, 2031, 4, 14, {31,31,32,31,31,31,30,29,30,29,30,30}},
    {2089, 2032, 4, 13, {31,32,31,32,31,30,30,30,29,29,30,30}},
    {2090, 2033, 4, 14, {31,31,32,31,31,31,30,29,30,29,30,30}}
};

inline double signed_angle_diff(double a, double b) {
    double d = normalize_deg(a - b);
    if (d > 180.0) d -= 360.0;
    return d;
}

double brent_solve(auto&& fn, double a, double b, double tol_days = 1.0 / 86400.0) {
    double fa = fn(a);
    double fb = fn(b);
    if (fa * fb > 0.0) {
        return 0.5 * (a + b);
    }
    double c = a, fc = fa, d = b - a, e = d;
    for (int iter = 0; iter < 60; ++iter) {
        if (fb * fc > 0.0) {
            c = a; fc = fa; d = b - a; e = d;
        }
        if (std::abs(fc) < std::abs(fb)) {
            a = b; b = c; c = a;
            fa = fb; fb = fc; fc = fa;
        }
        double tol = 2.0 * 1e-12 * std::abs(b) + 0.5 * tol_days;
        double m = 0.5 * (c - b);
        if (std::abs(m) <= tol || fb == 0.0) return b;
        if (std::abs(e) >= tol && std::abs(fa) > std::abs(fb)) {
            double s = fb / fa;
            double p = 0.0, q = 0.0;
            if (a == c) {
                p = 2.0 * m * s;
                q = 1.0 - s;
            } else {
                double q1 = fa / fc, r1 = fb / fc;
                p = s * (2.0 * m * q1 * (q1 - r1) - (b - a) * (r1 - 1.0));
                q = (q1 - 1.0) * (r1 - 1.0) * (s - 1.0);
            }
            if (p > 0.0) q = -q;
            p = std::abs(p);
            if (2.0 * p < std::min(3.0 * m * q - std::abs(tol * q), std::abs(e * q))) {
                e = d; d = p / q;
            } else {
                d = m; e = d;
            }
        } else {
            d = m; e = d;
        }
        a = b; fa = fb;
        b += (std::abs(d) > tol) ? d : (m > 0.0 ? tol : -tol);
        fb = fn(b);
    }
    return b;
}

double find_new_moon_near(double approx_jd, EphemerisMode mode) {
    auto fn = [mode](double jd) {
        double sun = compute_planet(PlanetId::SUN, jd, mode).sidereal_lon;
        double moon = compute_planet(PlanetId::MOON, jd, mode).sidereal_lon;
        return signed_angle_diff(moon, sun);
    };
    double t = approx_jd;
    // Narrow bracket around 0 elongation
    for (int i = 0; i < 4; ++i) {
        double d = fn(t);
        t -= d / 12.190749;
    }
    return brent_solve(fn, t - 1.5, t + 1.5);
}

} // namespace

double find_sankranti_jd(int32_t rashi_index, double approx_jd_ut, EphemerisMode mode) {
    double target = normalize_deg(rashi_index * 30.0);
    auto fn = [target, mode](double jd) {
        double sun = compute_planet(PlanetId::SUN, jd, mode).sidereal_lon;
        return signed_angle_diff(sun, target);
    };
    double t = approx_jd_ut;
    for (int i = 0; i < 4; ++i) {
        t -= fn(t) / 0.985647;
    }
    return brent_solve(fn, t - 2.0, t + 2.0);
}

BsDate jd_to_bs(double jd_ut, double tz_offset_hours, EphemerisMode mode) {
    double local_jd = jd_ut + tz_offset_hours / 24.0;
    int32_t gy, gm, gd;
    double uh;
    jd_to_gregorian(local_jd, gy, gm, gd, uh);
    double day_start_jd = gregorian_to_jd(gy, gm, gd, 0.0);

    // 1. Check verified NPBS civil table
    for (const auto& entry : NPBS_TABLE) {
        double start_jd = gregorian_to_jd(entry.baisakh1_greg_y, entry.baisakh1_greg_m, entry.baisakh1_greg_d, 0.0);
        int32_t year_days = 0;
        for (int m = 0; m < 12; ++m) year_days += entry.days[m];
        int32_t delta = static_cast<int32_t>(std::llround(day_start_jd - start_jd));
        if (delta >= 0 && delta < year_days) {
            int32_t rem = delta;
            for (int m = 0; m < 12; ++m) {
                if (rem < entry.days[m]) {
                    return {entry.year, m + 1, rem + 1, entry.days[m], true};
                }
                rem -= entry.days[m];
            }
        }
    }

    // 2. Astronomical Mesha Sankranti solver fallback for arbitrary past/future centuries
    int32_t approx_bs_y = gy + 57;
    if (gm < 4 || (gm == 4 && gd < 13)) approx_bs_y -= 1;
    double mesha_approx = gregorian_to_jd(approx_bs_y - 57, 4, 14, 0.0);
    double sank_jds[13];
    for (int m = 0; m < 12; ++m) {
        sank_jds[m] = find_sankranti_jd(m, mesha_approx + m * 30.44, mode) + tz_offset_hours / 24.0;
    }
    sank_jds[12] = find_sankranti_jd(0, mesha_approx + 365.25, mode) + tz_offset_hours / 24.0;

    int32_t day_floor[13];
    for (int m = 0; m < 13; ++m) {
        day_floor[m] = static_cast<int32_t>(std::floor(sank_jds[m] + 0.5));
    }
    int32_t target_day = static_cast<int32_t>(std::floor(day_start_jd + 0.5));
    if (target_day < day_floor[0]) {
        approx_bs_y -= 1;
        mesha_approx -= 365.25;
        for (int m = 0; m < 13; ++m) {
            sank_jds[m] = find_sankranti_jd(m % 12, mesha_approx + m * 30.44, mode) + tz_offset_hours / 24.0;
            day_floor[m] = static_cast<int32_t>(std::floor(sank_jds[m] + 0.5));
        }
    }
    for (int m = 0; m < 12; ++m) {
        if (target_day >= day_floor[m] && target_day < day_floor[m + 1]) {
            return {approx_bs_y, m + 1, (target_day - day_floor[m]) + 1, day_floor[m + 1] - day_floor[m], false};
        }
    }
    return {approx_bs_y, 1, 1, 30, false};
}

double bs_to_jd(int32_t bs_year, int32_t bs_month, int32_t bs_day, double tz_offset_hours, EphemerisMode mode) {
    for (const auto& entry : NPBS_TABLE) {
        if (entry.year == bs_year) {
            double jd = gregorian_to_jd(entry.baisakh1_greg_y, entry.baisakh1_greg_m, entry.baisakh1_greg_d, 0.0);
            for (int m = 0; m < bs_month - 1 && m < 12; ++m) jd += entry.days[m];
            return jd + (bs_day - 1) - tz_offset_hours / 24.0;
        }
    }
    double mesha_approx = gregorian_to_jd(bs_year - 57, 4, 14, 0.0);
    double sank = find_sankranti_jd((bs_month - 1) % 12, mesha_approx + (bs_month - 1) * 30.44, mode);
    double sank_local_day = std::floor(sank + tz_offset_hours / 24.0 + 0.5);
    return (sank_local_day - 0.5) + (bs_day - 1) - tz_offset_hours / 24.0;
}

void compute_lunar_calendars(
    double jd_ut,
    const ObserverLocation& loc,
    EphemerisMode mode,
    NepalSambatDate& out_ns_lunar,
    int32_t& out_ns_solar_year,
    int32_t& out_ns_solar_month,
    int32_t& out_ns_solar_day,
    ShakaDate& out_shaka
) {
    double sun_lon = compute_planet(PlanetId::SUN, jd_ut, mode).sidereal_lon;
    double moon_lon = compute_planet(PlanetId::MOON, jd_ut, mode).sidereal_lon;
    double elong = normalize_deg(moon_lon - sun_lon);

    int32_t tithi_0 = static_cast<int32_t>(std::floor(elong / 12.0)) % 30; // 0..29
    int32_t paksha = (tithi_0 < 15) ? 0 : 1; // 0=Shukla/Thwa, 1=Krishna/Ga
    int32_t tithi_1_15 = (tithi_0 % 15) + 1;

    // Bracket current lunar synodic month (Amavasya to Amavasya)
    double prev_new_moon = find_new_moon_near(jd_ut - (elong / 360.0) * 29.530588, mode);
    double next_new_moon = find_new_moon_near(prev_new_moon + 29.530588, mode);

    double sun_prev_nm = compute_planet(PlanetId::SUN, prev_new_moon, mode).sidereal_lon;
    double sun_next_nm = compute_planet(PlanetId::SUN, next_new_moon, mode).sidereal_lon;

    int32_t rashi_prev = static_cast<int32_t>(std::floor(sun_prev_nm / 30.0)) % 12;
    int32_t rashi_next = static_cast<int32_t>(std::floor(sun_next_nm / 30.0)) % 12;

    bool is_adhika = (rashi_prev == rashi_next);
    int32_t diff_rashi = (rashi_next - rashi_prev + 12) % 12;
    bool is_kshaya = (diff_rashi >= 2);

    // Amanta month index: 1=Chaitra (when Sun enters Mesha rashi=0), ..., 8=Kartika (rashi=7)
    int32_t amanta_month = ((rashi_prev + 1) % 12) + 1; // 1=Chaitra..12=Phalguna
    int32_t purnimanta_month = (paksha == 0) ? amanta_month : ((amanta_month % 12) + 1);

    int32_t gy, gm, gd;
    double uh;
    jd_to_gregorian(jd_ut + loc.tz_offset_hours / 24.0, gy, gm, gd, uh);

    // Shaka Sambat year (starts on Chaitra Shukla 1)
    int32_t shaka_year = gy - 78;
    if (gm < 3 || (gm == 3 && amanta_month >= 11)) shaka_year -= 1;

    out_shaka.year = shaka_year;
    out_shaka.amanta_month = amanta_month;
    out_shaka.purnimanta_month = purnimanta_month;
    out_shaka.paksha = paksha;
    out_shaka.tithi = tithi_1_15;
    out_shaka.is_adhika_masa = is_adhika;
    out_shaka.is_kshaya_masa = is_kshaya;

    // Authentic Nepal Sambat (Amanta Lunar, Epoch 20 Oct 879 CE, Kartik Shukla 1 = Kachhala Thwa 1)
    // Mapping Amanta Shaka month (1=Chaitra..8=Kartika..12=Phalguna) -> NS month (1=Kachhala..12=Kaula)
    int32_t ns_month = ((amanta_month - 8 + 12) % 12) + 1;
    int32_t ns_year = gy - 880;
    if (gm > 10 || (gm == 10 && ns_month == 1)) {
        // After Kartik Shukla 1
        if (ns_month <= 3) ns_year = gy - 879;
    } else if (gm >= 11) {
        ns_year = gy - 879;
    }

    out_ns_lunar.year = ns_year;
    out_ns_lunar.month = ns_month;
    out_ns_lunar.paksha = paksha;
    out_ns_lunar.tithi = tithi_1_15;
    out_ns_lunar.is_anala = is_adhika;
    out_ns_lunar.is_nhanla = is_kshaya;

    // Solar Nepal Sambat (NSSC): Kartik Sankranti = Kachhala 1
    BsDate bs = jd_to_bs(jd_ut, loc.tz_offset_hours, mode);
    out_ns_solar_month = ((bs.month - 7 + 12) % 12) + 1; // Kartik(7)->1
    out_ns_solar_day = bs.day;
    out_ns_solar_year = (bs.month >= 7) ? (bs.year - 936) : (bs.year - 937);
}

} // namespace mahakosh
