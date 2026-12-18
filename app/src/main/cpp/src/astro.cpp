// Astronomy layer: Swiss Ephemeris (Moshier) wrappers + classical Surya Siddhanta
// model + generic crossing (root) finders.
#include "core.hpp"

extern "C" {
#include "swephexp.h"
}

#include <cmath>

namespace mk {

namespace {
constexpr double D2R = M_PI / 180.0;
constexpr double R2D = 180.0 / M_PI;

constexpr int SID_MODES[6] = {SE_SIDM_LAHIRI, SE_SIDM_TRUE_CITRA, SE_SIDM_KRISHNAMURTI,
                              SE_SIDM_RAMAN, SE_SIDM_YUKTESHWAR, SE_SIDM_FAGAN_BRADLEY};

void applySidereal(const Settings& s) {
    int i = (s.ayanamsa < 0 || s.ayanamsa > 5) ? 0 : s.ayanamsa;
    swe_set_sid_mode(SID_MODES[i], 0, 0);
}

// ----------------------------------------------------------- Surya Siddhanta
// Constants from the Surya Siddhanta (Burgess 1860, ch. I & II).
namespace ss {
constexpr double CIVIL_DAYS = 1577917828.0;          // civil days in a Mahayuga
constexpr double YUGA_YEARS = 4320000.0;
constexpr double KALPA_YEARS = 4320000000.0;
constexpr double KALPA_YEARS_AT_KALI = 1955880000.0; // years of the Kalpa elapsed at Kali epoch
// Kali epoch: midnight at the Ujjain meridian (75.7683 E) starting 18 Feb 3102 BCE (Julian).
constexpr double EPOCH_JD = 588465.5 - 75.7683 / 360.0;
constexpr double YEAR_DAYS = CIVIL_DAYS / YUGA_YEARS;

double frac(double x) { return x - std::floor(x); }
double meanLon(double revPerYuga, double ah) { return frac(revPerYuga * ah / CIVIL_DAYS) * 360.0; }
double apsis(double revPerKalpa, double ah) {
    return frac(revPerKalpa * (KALPA_YEARS_AT_KALI + ah / YEAR_DAYS) / KALPA_YEARS) * 360.0;
}
// Epicycle circumference varies between the value at the end of even quadrants
// (K = 0, 180) and odd quadrants (K = 90, 270).
double epicycle(double even, double odd, double K) {
    return even - (even - odd) * std::fabs(std::sin(K * D2R));
}
// Equation of centre: kendra = apsis - planet, additive in the first six signs.
double mandaEq(double planet, double aps, double pe, double po) {
    double K = norm360(aps - planet);
    double p = epicycle(pe, po, K) / 360.0;
    return std::asin(p * std::sin(K * D2R)) * R2D;
}
// Conjunction (sighra) equation: kendra = sighrocca - planet, additive in the first six signs.
double sighraEq(double planet, double conj, double pe, double po) {
    double K = norm360(conj - planet);
    double p = epicycle(pe, po, K) / 360.0;
    return std::atan2(p * std::sin(K * D2R), 1.0 + p * std::cos(K * D2R)) * R2D;
}

struct StarPlanet { double rev, apsisRev, mandaE, mandaO, sighraE, sighraO; bool inferior; };
// rev = revolutions/Mahayuga of the mean planet (superior) or of its sighrocca (inferior).
constexpr StarPlanet MARS_C    {2296832.0, 204.0, 75.0, 72.0, 235.0, 232.0, false};
constexpr StarPlanet MERCURY_C {17937060.0, 368.0, 30.0, 28.0, 133.0, 132.0, true};
constexpr StarPlanet JUPITER_C {364220.0, 900.0, 33.0, 32.0, 72.0, 70.0, false};
constexpr StarPlanet VENUS_C   {7022376.0, 535.0, 12.0, 11.0, 262.0, 260.0, true};
constexpr StarPlanet SATURN_C  {146568.0, 39.0, 49.0, 48.0, 40.0, 39.0, false};

double starPlanet(const StarPlanet& c, double ah) {
    double meanSun = meanLon(YUGA_YEARS, ah);
    double mean = c.inferior ? meanSun : meanLon(c.rev, ah);
    double conj = c.inferior ? meanLon(c.rev, ah) : meanSun;
    double aps = apsis(c.apsisRev, ah);
    // Classical four-step process (Surya Siddhanta II.43-45).
    double p1 = mean + 0.5 * sighraEq(mean, conj, c.sighraE, c.sighraO);
    double p2 = p1 + 0.5 * mandaEq(p1, aps, c.mandaE, c.mandaO);
    double p3 = mean + mandaEq(p2, aps, c.mandaE, c.mandaO);
    return norm360(p3 + sighraEq(p3, conj, c.sighraE, c.sighraO));
}

double longitude(int planet, double jdUt) {
    double ah = jdUt - EPOCH_JD;
    switch (planet) {
        case SUN: {
            double m = meanLon(YUGA_YEARS, ah);
            return norm360(m + mandaEq(m, apsis(387.0, ah), 14.0, 13.0 + 40.0 / 60.0));
        }
        case MOON: {
            double m = meanLon(57753336.0, ah);
            double aps = norm360(90.0 + meanLon(488203.0, ah));  // apogee was at 90 deg at Kali
            return norm360(m + mandaEq(m, aps, 32.0, 31.0 + 40.0 / 60.0));
        }
        case MARS: return starPlanet(MARS_C, ah);
        case MERCURY: return starPlanet(MERCURY_C, ah);
        case JUPITER: return starPlanet(JUPITER_C, ah);
        case VENUS: return starPlanet(VENUS_C, ah);
        case SATURN: return starPlanet(SATURN_C, ah);
        case RAHU: return norm360(180.0 - meanLon(232238.0, ah));  // node was at 180 deg at Kali
        case KETU: return norm360(360.0 - meanLon(232238.0, ah));
        default: return 0.0;
    }
}
} // namespace ss

Body drikBody(int planet, double jdUt, const Settings& s) {
    applySidereal(s);
    int ipl = SE_SUN;
    switch (planet) {
        case SUN: ipl = SE_SUN; break;
        case MOON: ipl = SE_MOON; break;
        case MARS: ipl = SE_MARS; break;
        case MERCURY: ipl = SE_MERCURY; break;
        case JUPITER: ipl = SE_JUPITER; break;
        case VENUS: ipl = SE_VENUS; break;
        case SATURN: ipl = SE_SATURN; break;
        default: ipl = s.trueNode ? SE_TRUE_NODE : SE_MEAN_NODE; break;
    }
    double xx[6] = {0};
    char err[AS_MAXCH];
    swe_calc_ut(jdUt, ipl, SEFLG_MOSEPH | SEFLG_SIDEREAL | SEFLG_SPEED, xx, err);
    Body b{norm360(xx[0]), xx[1], xx[3]};
    if (planet == KETU) { b.lon = norm360(b.lon + 180.0); b.lat = -b.lat; }
    return b;
}

Body ssBody(int planet, double jdUt) {
    Body b;
    b.lon = ss::longitude(planet, jdUt);
    double a = ss::longitude(planet, jdUt - 0.5), c = ss::longitude(planet, jdUt + 0.5);
    b.speed = wrap180(c - a);
    return b;
}
} // namespace

double norm360(double x) {
    x = std::fmod(x, 360.0);
    return x < 0 ? x + 360.0 : x;
}
double wrap180(double x) {
    x = norm360(x);
    return x > 180.0 ? x - 360.0 : x;
}
double julday(int y, int m, int d, double hourUt) { return swe_julday(y, m, d, hourUt, SE_GREG_CAL); }
void revjul(double jd, int& y, int& m, int& d, double& hour) { swe_revjul(jd, SE_GREG_CAL, &y, &m, &d, &hour); }
int civilDay(double jdUt, double tz) { return static_cast<int>(std::floor(jdUt + tz / 24.0 + 0.5)); }
int dayNumber(int y, int m, int d) { return static_cast<int>(std::lround(julday(y, m, d, 12.0))); }
void dayNumberToDate(int n, int& y, int& m, int& d) {
    double h;
    revjul(static_cast<double>(n), y, m, d, h);
}
int weekday(int dayNum) { return ((dayNum + 1) % 7 + 7) % 7; }

double ayanamsa(double jdUt, const Settings& s) {
    applySidereal(s);
    double a = 0;
    char err[AS_MAXCH];
    swe_get_ayanamsa_ex_ut(jdUt, SEFLG_MOSEPH, &a, err);
    return a;
}

Body body(int planet, double jdUt, const Settings& s) {
    return s.engine == Engine::SuryaSiddhanta ? ssBody(planet, jdUt) : drikBody(planet, jdUt, s);
}
double sunLon(double jdUt, const Settings& s) {
    return s.engine == Engine::SuryaSiddhanta ? ss::longitude(SUN, jdUt) : drikBody(SUN, jdUt, s).lon;
}
double moonLon(double jdUt, const Settings& s) {
    return s.engine == Engine::SuryaSiddhanta ? ss::longitude(MOON, jdUt) : drikBody(MOON, jdUt, s).lon;
}
double elongation(double jdUt, const Settings& s) { return norm360(moonLon(jdUt, s) - sunLon(jdUt, s)); }

void houseCusps(double jdUt, const Place& p, const Settings& s, char hsys,
                std::array<double, 12>& cusps, double& asc, double& mc) {
    applySidereal(s);
    double c[13] = {0}, a[10] = {0};
    swe_houses_ex(jdUt, SEFLG_SIDEREAL | SEFLG_MOSEPH, p.lat, p.lon, hsys, c, a);
    for (int i = 0; i < 12; ++i) cusps[i] = norm360(c[i + 1]);
    asc = norm360(a[0]);
    mc = norm360(a[1]);
}

double ascendant(double jdUt, const Place& p, const Settings& s) {
    std::array<double, 12> c{};
    double asc = 0, mc = 0;
    houseCusps(jdUt, p, s, 'W', c, asc, mc);
    return asc;
}

double riseSet(int which, double jdStart, const Place& p, bool rise) {
    double geo[3] = {p.lon, p.lat, p.elev};
    double t = 0;
    char err[AS_MAXCH];
    int r = swe_rise_trans(jdStart, which == 0 ? SE_SUN : SE_MOON, nullptr, SEFLG_MOSEPH,
                           rise ? SE_CALC_RISE : SE_CALC_SET, geo, 1013.25, 15.0, &t, err);
    return r == 0 ? t : 0.0;
}

namespace {
template <class F>
double bisect(F diff, double a, double b) {
    double fa = diff(a);
    for (int i = 0; i < 60 && (b - a) > 0.5 / 86400.0; ++i) {
        double m = 0.5 * (a + b);
        double fm = diff(m);
        if ((fa < 0) == (fm < 0)) { a = m; fa = fm; } else { b = m; }
    }
    return 0.5 * (a + b);
}
} // namespace

double nextCrossing(const AngleFn& fn, double target, double t0, double step, double span) {
    auto diff = [&](double t) { return wrap180(fn(t) - target); };
    double prev = diff(t0);
    for (double t = t0 + step; t <= t0 + span + 1e-9; t += step) {
        double cur = diff(t);
        if (prev < 0 && cur >= 0 && (cur - prev) < 90.0) return bisect(diff, t - step, t);
        prev = cur;
    }
    return 0.0;
}

double prevCrossing(const AngleFn& fn, double target, double t0, double step, double span) {
    auto diff = [&](double t) { return wrap180(fn(t) - target); };
    double later = diff(t0);
    for (double t = t0 - step; t >= t0 - span - 1e-9; t -= step) {
        double cur = diff(t);
        if (cur < 0 && later >= 0 && (later - cur) < 90.0) return bisect(diff, t, t + step);
        later = cur;
    }
    return 0.0;
}

} // namespace mk
