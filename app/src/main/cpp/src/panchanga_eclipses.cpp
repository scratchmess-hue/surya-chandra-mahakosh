#include "panchanga_eclipses.hpp"
#include "ephemeris_engine.hpp"
#include "solar_lunar_calendar.hpp"
#include <algorithm>
#include <cmath>

namespace mahakosh {

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double DEG2RAD = PI / 180.0;
constexpr double RAD2DEG = 180.0 / PI;

inline double sind(double d) { return std::sin(d * DEG2RAD); }
inline double cosd(double d) { return std::cos(d * DEG2RAD); }

void ecliptic_to_equatorial(double lon_deg, double lat_deg, double eps_deg, double& ra_deg, double& dec_deg) {
    double sin_dec = sind(lat_deg) * cosd(eps_deg) + cosd(lat_deg) * sind(eps_deg) * sind(lon_deg);
    dec_deg = std::asin(std::clamp(sin_dec, -1.0, 1.0)) * RAD2DEG;
    double y = sind(lon_deg) * cosd(eps_deg) - std::tan(lat_deg * DEG2RAD) * sind(eps_deg);
    double x = cosd(lon_deg);
    ra_deg = normalize_deg(std::atan2(y, x) * RAD2DEG);
}

double body_altitude_deg(PlanetId id, double jd_ut, const ObserverLocation& loc) {
    auto p = compute_planet(id, jd_ut, EphemerisMode::DRIK_GANITA);
    double eps = true_obliquity_deg(jd_ut_to_tt(jd_ut));
    double ra = 0.0, dec = 0.0;
    ecliptic_to_equatorial(p.tropical_lon, p.latitude, eps, ra, dec);
    double lst = normalize_deg(gast_degrees(jd_ut) + loc.longitude_deg);
    double H = lst - ra;
    double sin_alt = sind(loc.latitude_deg) * sind(dec) + cosd(loc.latitude_deg) * cosd(dec) * cosd(H);
    double alt = std::asin(std::clamp(sin_alt, -1.0, 1.0)) * RAD2DEG;
    if (id == PlanetId::MOON) {
        // Horizontal parallax correction (~0.95° mean)
        double hp = std::asin(6378.14 / (p.distance_au * 149597870.7)) * RAD2DEG;
        alt -= hp * cosd(alt);
    }
    return alt;
}

double find_crossing(PlanetId id, double jd_start, double jd_end, double target_alt, const ObserverLocation& loc, bool rising) {
    double best_jd = 0.5 * (jd_start + jd_end);
    double step = (jd_end - jd_start) / 24.0;
    double prev_f = body_altitude_deg(id, jd_start, loc) - target_alt;
    for (int i = 1; i <= 24; ++i) {
        double t1 = jd_start + i * step;
        double f1 = body_altitude_deg(id, t1, loc) - target_alt;
        bool crossed = rising ? (prev_f <= 0.0 && f1 >= 0.0) : (prev_f >= 0.0 && f1 <= 0.0);
        if (crossed) {
            double a = t1 - step, b = t1;
            double fa = prev_f;
            for (int iter = 0; iter < 30; ++iter) {
                double m = 0.5 * (a + b);
                double fm = body_altitude_deg(id, m, loc) - target_alt;
                if ((fa <= 0.0 && fm <= 0.0) || (fa >= 0.0 && fm >= 0.0)) {
                    a = m; fa = fm;
                } else {
                    b = m;
                }
                if (std::abs(b - a) < 1.0 / 86400.0) break;
            }
            best_jd = 0.5 * (a + b);
            break;
        }
        prev_f = f1;
    }
    return best_jd;
}

inline double signed_mod(double x, double m) {
    double r = std::fmod(x, m);
    return (r < 0.0) ? (r + m) : r;
}

double solve_anga_transition(auto&& fn, double jd_ref, double step_deg, int32_t target_idx, bool forward) {
    double target = target_idx * step_deg;
    auto err = [&](double jd) {
        double v = normalize_deg(fn(jd));
        double d = normalize_deg(v - target);
        if (d > 180.0) d -= 360.0;
        return d;
    };
    double t = jd_ref;
    double dir = forward ? 1.0 : -1.0;
    // Bracket using 1-hour steps up to 48 hours
    double prev_t = t;
    double prev_e = err(prev_t);
    for (int h = 1; h <= 48; ++h) {
        double cur_t = jd_ref + dir * (h / 24.0);
        double cur_e = err(cur_t);
        if (prev_e * cur_e <= 0.0 && std::abs(prev_e - cur_e) < 90.0) {
            double a = std::min(prev_t, cur_t);
            double b = std::max(prev_t, cur_t);
            double fa = err(a);
            for (int iter = 0; iter < 36; ++iter) {
                double m = 0.5 * (a + b);
                double fm = err(m);
                if (fa * fm <= 0.0) {
                    b = m;
                } else {
                    a = m; fa = fm;
                }
                if (std::abs(b - a) < 1.0 / 86400.0) break;
            }
            return 0.5 * (a + b);
        }
        prev_t = cur_t;
        prev_e = cur_e;
    }
    return jd_ref;
}

} // namespace

void compute_rise_set(
    double jd_ut_midnight_local,
    const ObserverLocation& loc,
    double& out_sunrise_jd,
    double& out_sunset_jd,
    double& out_solar_noon_jd,
    double& out_moonrise_jd,
    double& out_moonset_jd
) {
    // Standard refraction (-0.8333° for Sun upper limb) + observer elevation dip
    double dip_deg = 0.0347 * std::sqrt(std::max(0.0, loc.elevation_m));
    double sun_target = -0.8333 - dip_deg;
    double moon_target = -0.5833 - dip_deg;

    out_sunrise_jd = find_crossing(PlanetId::SUN, jd_ut_midnight_local, jd_ut_midnight_local + 0.65, sun_target, loc, true);
    out_sunset_jd = find_crossing(PlanetId::SUN, jd_ut_midnight_local + 0.35, jd_ut_midnight_local + 1.0, sun_target, loc, false);
    out_solar_noon_jd = 0.5 * (out_sunrise_jd + out_sunset_jd);
    out_moonrise_jd = find_crossing(PlanetId::MOON, jd_ut_midnight_local, jd_ut_midnight_local + 1.0, moon_target, loc, true);
    out_moonset_jd = find_crossing(PlanetId::MOON, jd_ut_midnight_local, jd_ut_midnight_local + 1.0, moon_target, loc, false);
}

DailyPanchanga compute_daily_panchanga(
    int32_t greg_year,
    int32_t greg_month,
    int32_t greg_day,
    const ObserverLocation& loc,
    EphemerisMode mode,
    AyanamsaType ayanamsa
) {
    DailyPanchanga p;
    p.greg_year = greg_year;
    p.greg_month = greg_month;
    p.greg_day = greg_day;

    double jd_local_midnight_ut = gregorian_to_jd(greg_year, greg_month, greg_day, 0.0) - loc.tz_offset_hours / 24.0;
    compute_rise_set(jd_local_midnight_ut, loc, p.sunrise_jd_ut, p.sunset_jd_ut, p.solar_noon_jd_ut, p.moonrise_jd_ut, p.moonset_jd_ut);
    p.jd_ut = p.sunrise_jd_ut;
    p.dinamana_hours = (p.sunset_jd_ut - p.sunrise_jd_ut) * 24.0;
    p.ratrimana_hours = 24.0 - p.dinamana_hours;

    // Vaara (0=Sunday..6=Saturday) anchored at Sunrise
    int64_t jd_noon_idx = static_cast<int64_t>(std::floor(gregorian_to_jd(greg_year, greg_month, greg_day, 12.0) + 0.5));
    p.vaara = static_cast<int32_t>((jd_noon_idx + 1) % 7);

    p.bs = jd_to_bs(p.sunrise_jd_ut, loc.tz_offset_hours, mode);
    p.kali_yuga_year = greg_year + 3101 + (greg_month >= 4 ? 1 : 0);
    compute_lunar_calendars(p.sunrise_jd_ut, loc, mode, p.ns_lunar, p.ns_solar_year, p.ns_solar_month, p.ns_solar_day, p.shaka);

    auto sun = compute_planet(PlanetId::SUN, p.sunrise_jd_ut, mode, ayanamsa);
    auto moon = compute_planet(PlanetId::MOON, p.sunrise_jd_ut, mode, ayanamsa);
    p.sun_sidereal_lon = sun.sidereal_lon;
    p.moon_sidereal_lon = moon.sidereal_lon;
    p.ayanamsa_deg = compute_ayanamsa(p.sunrise_jd_ut, ayanamsa);

    double elong = normalize_deg(moon.sidereal_lon - sun.sidereal_lon);
    p.moon_illumination_pct = 50.0 * (1.0 - std::cos(elong * DEG2RAD));

    // Ritu & Ayana
    int32_t sun_rashi = static_cast<int32_t>(std::floor(sun.sidereal_lon / 30.0)) % 12;
    p.ritu = ((sun_rashi - 11 + 12) % 12) / 2; // Meena-Mesha = Vasanta (0)
    p.ayana = (sun.tropical_lon >= 90.0 && sun.tropical_lon < 270.0) ? 1 : 0; // Dakshinayana vs Uttarayana

    // 1. Tithi (12 deg step)
    auto tithi_fn = [mode, ayanamsa](double jd) {
        return normalize_deg(compute_planet(PlanetId::MOON, jd, mode, ayanamsa).sidereal_lon - compute_planet(PlanetId::SUN, jd, mode, ayanamsa).sidereal_lon);
    };
    p.tithi.index = static_cast<int32_t>(std::floor(elong / 12.0)) % 30;
    p.tithi.fraction_elapsed = signed_mod(elong, 12.0) / 12.0;
    p.tithi.start_jd_ut = solve_anga_transition(tithi_fn, p.sunrise_jd_ut, 12.0, p.tithi.index, false);
    p.tithi.end_jd_ut = solve_anga_transition(tithi_fn, p.sunrise_jd_ut, 12.0, (p.tithi.index + 1) % 30, true);

    // Check Kshaya / Vriddhi Tithi against next day sunrise
    double next_sunrise = p.sunrise_jd_ut + 1.0;
    double elong_next = normalize_deg(compute_planet(PlanetId::MOON, next_sunrise, mode, ayanamsa).sidereal_lon - compute_planet(PlanetId::SUN, next_sunrise, mode, ayanamsa).sidereal_lon);
    int32_t tithi_next = static_cast<int32_t>(std::floor(elong_next / 12.0)) % 30;
    p.is_vriddhi_tithi = (tithi_next == p.tithi.index);
    p.is_kshaya_tithi = (((tithi_next - p.tithi.index + 30) % 30) >= 2);
    p.next_tithi.index = (p.tithi.index + 1) % 30;
    p.next_tithi.start_jd_ut = p.tithi.end_jd_ut;
    p.next_tithi.end_jd_ut = solve_anga_transition(tithi_fn, p.tithi.end_jd_ut + 0.05, 12.0, (p.tithi.index + 2) % 30, true);

    // 2. Nakshatra (13°20' = 360/27 deg)
    constexpr double NAK_STEP = 360.0 / 27.0;
    auto nak_fn = [mode, ayanamsa](double jd) {
        return compute_planet(PlanetId::MOON, jd, mode, ayanamsa).sidereal_lon;
    };
    p.nakshatra.index = static_cast<int32_t>(std::floor(moon.sidereal_lon / NAK_STEP)) % 27;
    p.nakshatra.fraction_elapsed = signed_mod(moon.sidereal_lon, NAK_STEP) / NAK_STEP;
    p.nakshatra.start_jd_ut = solve_anga_transition(nak_fn, p.sunrise_jd_ut, NAK_STEP, p.nakshatra.index, false);
    p.nakshatra.end_jd_ut = solve_anga_transition(nak_fn, p.sunrise_jd_ut, NAK_STEP, (p.nakshatra.index + 1) % 27, true);

    // 3. Yoga (Sun + Moon sidereal, 13°20' step)
    auto yoga_fn = [mode, ayanamsa](double jd) {
        return normalize_deg(compute_planet(PlanetId::MOON, jd, mode, ayanamsa).sidereal_lon + compute_planet(PlanetId::SUN, jd, mode, ayanamsa).sidereal_lon);
    };
    double yoga_val = normalize_deg(moon.sidereal_lon + sun.sidereal_lon);
    p.yoga.index = static_cast<int32_t>(std::floor(yoga_val / NAK_STEP)) % 27;
    p.yoga.fraction_elapsed = signed_mod(yoga_val, NAK_STEP) / NAK_STEP;
    p.yoga.start_jd_ut = solve_anga_transition(yoga_fn, p.sunrise_jd_ut, NAK_STEP, p.yoga.index, false);
    p.yoga.end_jd_ut = solve_anga_transition(yoga_fn, p.sunrise_jd_ut, NAK_STEP, (p.yoga.index + 1) % 27, true);

    // 4. Karana (6 deg elongation step)
    p.karana.index = static_cast<int32_t>(std::floor(elong / 6.0)) % 60;
    p.karana.fraction_elapsed = signed_mod(elong, 6.0) / 6.0;
    p.karana.start_jd_ut = solve_anga_transition(tithi_fn, p.sunrise_jd_ut, 6.0, p.karana.index, false);
    p.karana.end_jd_ut = solve_anga_transition(tithi_fn, p.sunrise_jd_ut, 6.0, (p.karana.index + 1) % 60, true);

    // 5. Dinamana Muhurtas (8 equal daytime segments)
    double seg = (p.sunset_jd_ut - p.sunrise_jd_ut) / 8.0;
    static constexpr int RAHU_SEG[7] = {7, 1, 6, 4, 5, 3, 2};
    static constexpr int YAMA_SEG[7] = {4, 3, 2, 1, 0, 6, 5};
    static constexpr int GULI_SEG[7] = {6, 5, 4, 3, 2, 1, 0};

    p.rahu_kalam_start = p.sunrise_jd_ut + RAHU_SEG[p.vaara] * seg;
    p.rahu_kalam_end   = p.rahu_kalam_start + seg;
    p.yamaganda_start  = p.sunrise_jd_ut + YAMA_SEG[p.vaara] * seg;
    p.yamaganda_end    = p.yamaganda_start + seg;
    p.gulika_start     = p.sunrise_jd_ut + GULI_SEG[p.vaara] * seg;
    p.gulika_end       = p.gulika_start + seg;

    double muhurta = (p.sunset_jd_ut - p.sunrise_jd_ut) / 15.0;
    p.abhijit_start = p.solar_noon_jd_ut - 0.5 * muhurta;
    p.abhijit_end   = p.solar_noon_jd_ut + 0.5 * muhurta;
    p.brahma_start  = p.sunrise_jd_ut - (96.0 / 1440.0);
    p.brahma_end    = p.sunrise_jd_ut - (48.0 / 1440.0);

    return p;
}

std::vector<EclipseEvent> find_eclipses_in_year(int32_t greg_year, const ObserverLocation& loc) {
    std::vector<EclipseEvent> events;
    double jd_start = gregorian_to_jd(greg_year, 1, 1, 0.0);
    double jd_end = gregorian_to_jd(greg_year, 12, 31, 23.9);

    // Scan syzygies every 0.5 day for nodal proximity (|Moon_lat| < 1.55 deg)
    for (double jd = jd_start; jd <= jd_end; jd += 0.5) {
        auto sun = compute_planet(PlanetId::SUN, jd);
        auto moon = compute_planet(PlanetId::MOON, jd);
        double elong = normalize_deg(moon.sidereal_lon - sun.sidereal_lon);

        // Near New Moon (Solar Eclipse candidate)
        if ((elong < 8.0 || elong > 352.0) && std::abs(moon.latitude) < 1.58) {
            // Refine peak syzygy
            double t = jd;
            for (int i = 0; i < 6; ++i) {
                auto s2 = compute_planet(PlanetId::SUN, t);
                auto m2 = compute_planet(PlanetId::MOON, t);
                double d = normalize_deg(m2.sidereal_lon - s2.sidereal_lon);
                if (d > 180.0) d -= 360.0;
                t -= d / 12.19;
            }
            auto m_peak = compute_planet(PlanetId::MOON, t);
            double gamma_proxy = std::abs(m_peak.latitude) / 1.543;
            if (gamma_proxy < 1.0) {
                double mag = std::max(0.0, 1.02 - gamma_proxy);
                // Avoid duplicates within 10 days
                if (events.empty() || std::abs(t - events.back().peak_jd_ut) > 10.0) {
                    EclipseEvent ev;
                    ev.is_solar = true;
                    ev.type = (mag >= 0.99) ? 2 : (mag >= 0.92 ? 1 : 0);
                    ev.peak_jd_ut = t;
                    double half_dur = (1.0 + 0.8 * mag) / 24.0;
                    ev.sparsha_jd_ut = t - half_dur;
                    ev.moksha_jd_ut = t + half_dur;
                    ev.magnitude = mag;
                    ev.sutak_start_jd_ut = ev.sparsha_jd_ut - 0.5; // 12 hours before
                    (void)loc;
                    events.push_back(ev);
                }
            }
        }
        // Near Full Moon (Lunar Eclipse candidate)
        if (std::abs(elong - 180.0) < 8.0 && std::abs(moon.latitude) < 1.05) {
            double t = jd;
            for (int i = 0; i < 6; ++i) {
                auto s2 = compute_planet(PlanetId::SUN, t);
                auto m2 = compute_planet(PlanetId::MOON, t);
                double d = normalize_deg(m2.sidereal_lon - s2.sidereal_lon) - 180.0;
                t -= d / 12.19;
            }
            auto m_peak = compute_planet(PlanetId::MOON, t);
            double mag = std::max(0.0, (1.02 - std::abs(m_peak.latitude)) / 0.53);
            if (mag > 0.05 && (events.empty() || std::abs(t - events.back().peak_jd_ut) > 10.0)) {
                EclipseEvent ev;
                ev.is_solar = false;
                ev.type = (mag >= 1.0) ? 2 : 0;
                ev.peak_jd_ut = t;
                double half_dur = (1.2 + 0.6 * std::min(1.5, mag)) / 24.0;
                ev.sparsha_jd_ut = t - half_dur;
                ev.moksha_jd_ut = t + half_dur;
                ev.magnitude = mag;
                ev.sutak_start_jd_ut = ev.sparsha_jd_ut - (9.0 / 24.0); // 9 hours before
                events.push_back(ev);
            }
        }
    }
    return events;
}

} // namespace mahakosh
