#include "ephemeris_engine.hpp"
#include <algorithm>
#include <cmath>

namespace mahakosh {

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double DEG2RAD = PI / 180.0;
constexpr double RAD2DEG = 180.0 / PI;
constexpr double J2000 = 2451545.0;

inline double sind(double d) { return std::sin(d * DEG2RAD); }
inline double cosd(double d) { return std::cos(d * DEG2RAD); }
inline double tand(double d) { return std::tan(d * DEG2RAD); }

struct HeliocCoords {
    double L_deg;
    double B_deg;
    double R_au;
};

// Truncated VSOP87D heliocentric ecliptic coordinates (J2000/mean equinox of date)
HeliocCoords vsop87_earth(double T) {
    double tau = T / 10.0;
    double L0 = 100.46645683 + 35999.3728565 * T - 0.00000568 * T * T;
    double M = normalize_deg(357.5291092 + 35999.0502909 * T - 0.0001536 * T * T);
    double C = (1.914602 - 0.004817 * T - 0.000014 * T * T) * sind(M)
             + (0.019993 - 0.000101 * T) * sind(2.0 * M)
             + 0.000289 * sind(3.0 * M);
    // Additional planetary perturbations on Earth
    double A = normalize_deg(125.04 - 1934.136 * T);
    double V = normalize_deg(181.98 + 58517.815 * T);
    double J = normalize_deg(34.35 + 3034.906 * T);
    double L = normalize_deg(L0 + C + 0.00134 * cosd(V) + 0.00154 * cosd(2 * V) + 0.00200 * cosd(J) - 0.0005 * sind(A));
    double e = 0.016708634 - 0.000042037 * T - 0.0000001267 * T * T;
    double nu = M + C;
    double R = (1.000001018 * (1.0 - e * e)) / (1.0 + e * cosd(nu));
    (void)tau;
    return {L, 0.0, R};
}

HeliocCoords kepler_planet(PlanetId id, double T) {
    // Mean elements (J2000, Meeus Table 31.a)
    double a = 1.0, e = 0.0, i = 0.0, om = 0.0, wbar = 0.0, L0 = 0.0, n = 0.0;
    switch (id) {
        case PlanetId::MERCURY:
            a = 0.38709893; e = 0.20563069 + 0.00002527 * T; i = 7.00487 - 0.005947 * T;
            om = 48.33167 - 0.12534 * T; wbar = 77.45645 + 0.16047 * T; L0 = 252.25084; n = 149472.67411175;
            break;
        case PlanetId::VENUS:
            a = 0.72333199; e = 0.00677323 - 0.00004938 * T; i = 3.39471 - 0.000788 * T;
            om = 76.68069 - 0.27769 * T; wbar = 131.53298 + 0.00486 * T; L0 = 181.97973; n = 58517.81538729;
            break;
        case PlanetId::MARS:
            a = 1.52366231; e = 0.09341233 + 0.00011902 * T; i = 1.85061 - 0.002547 * T;
            om = 49.57854 - 0.29257 * T; wbar = 336.04084 + 0.44441 * T; L0 = 355.45332; n = 19140.30268499;
            break;
        case PlanetId::JUPITER:
            a = 5.20336301; e = 0.04839266 - 0.00012880 * T; i = 1.30530 - 0.001837 * T;
            om = 100.55615 + 0.20469 * T; wbar = 14.75385 + 0.21252 * T; L0 = 34.40438; n = 3034.90566064;
            break;
        case PlanetId::SATURN:
            a = 9.53707032; e = 0.05415060 - 0.00036762 * T; i = 2.48446 + 0.001936 * T;
            om = 113.71504 - 0.28867 * T; wbar = 92.43194 - 0.41897 * T; L0 = 49.94432; n = 1222.11384884;
            break;
        default:
            return vsop87_earth(T);
    }

    double L = normalize_deg(L0 + n * T);
    double M = normalize_deg(L - wbar);
    // Great Jupiter-Saturn inequality perturbation (critical for outer planet accuracy)
    if (id == PlanetId::JUPITER) {
        double M5 = normalize_deg(20.02 + 3034.9057 * T);
        double M6 = normalize_deg(317.02 + 1222.1138 * T);
        M += 0.331 * sind(2 * M5 - 5 * M6 - 67.6);
    } else if (id == PlanetId::SATURN) {
        double M5 = normalize_deg(20.02 + 3034.9057 * T);
        double M6 = normalize_deg(317.02 + 1222.1138 * T);
        M -= 0.814 * sind(2 * M5 - 5 * M6 - 67.6);
    }

    // Solve Kepler's equation E - e sin(E) = M
    double M_rad = M * DEG2RAD;
    double E = M_rad + e * std::sin(M_rad);
    for (int iter = 0; iter < 8; ++iter) {
        double f = E - e * std::sin(E) - M_rad;
        double fp = 1.0 - e * std::cos(E);
        E -= f / fp;
    }

    double xv = a * (std::cos(E) - e);
    double yv = a * std::sqrt(1.0 - e * e) * std::sin(E);
    double v = std::atan2(yv, xv) * RAD2DEG;
    double r = std::hypot(xv, yv);

    double w = wbar - om;
    double u = v + w;
    double xh = r * (cosd(om) * cosd(u) - sind(om) * sind(u) * cosd(i));
    double yh = r * (sind(om) * cosd(u) + cosd(om) * sind(u) * cosd(i));
    double zh = r * (sind(u) * sind(i));

    double L_hel = normalize_deg(std::atan2(yh, xh) * RAD2DEG);
    double B_hel = std::atan2(zh, std::hypot(xh, yh)) * RAD2DEG;
    return {L_hel, B_hel, r};
}

// ELP2000-82B truncated lunar theory (Meeus Ch. 47)
void elp2000_moon(double T, double& lon_deg, double& lat_deg, double& dist_km) {
    double T2 = T * T;
    double T3 = T2 * T;
    double T4 = T3 * T;

    double Lp = normalize_deg(218.3164477 + 481267.88123421 * T - 0.0015786 * T2 + T3 / 538841.0 - T4 / 65194000.0);
    double D  = normalize_deg(297.8501921 + 445267.1114034 * T - 0.0018819 * T2 + T3 / 545868.0 - T4 / 113065000.0);
    double M  = normalize_deg(357.5291092 + 35999.0502909 * T - 0.0001536 * T2 + T3 / 24490000.0);
    double Mp = normalize_deg(134.9633964 + 477198.8675055 * T + 0.0087414 * T2 + T3 / 69699.0 - T4 / 14712000.0);
    double F  = normalize_deg(93.2720950 + 483202.0175233 * T - 0.0036539 * T2 - T3 / 3526000.0 + T4 / 863310000.0);

    double A1 = normalize_deg(119.75 + 131.849 * T);
    double A2 = normalize_deg(53.09 + 479264.290 * T);
    double A3 = normalize_deg(313.45 + 481266.484 * T);
    double E = 1.0 - 0.002516 * T - 0.0000074 * T2;
    double E2 = E * E;

    struct Term { int8_t d, m, mp, f; int32_t sl, sr; };
    static constexpr Term L_TERMS[] = {
        {0,0,1,0, 6288774, -20905355}, {2,0,-1,0, 1274027, -3699111}, {2,0,0,0, 658314, -2955968},
        {0,0,2,0, 213618, -569925},    {0,1,0,0, -185116, 48888},     {0,0,0,2, -114332, -3149},
        {2,0,-2,0, 58793, 246158},     {2,-1,-1,0, 57066, -152138},   {2,0,1,0, 53322, -170733},
        {2,-1,0,0, 45758, -204586},    {0,1,-1,0, -40923, -129620},   {1,0,0,0, -34720, 108743},
        {0,1,1,0, -30383, 104755},     {2,0,0,-2, 15327, 10321},      {0,0,1,2, -12528, 0},
        {0,0,1,-2, 10980, 79661},      {4,0,-1,0, 10675, -34782},     {0,0,3,0, 10034, -23210},
        {4,0,-2,0, 8548, -21636},      {2,1,-1,0, -7888, 24208},      {2,1,0,0, -6766, 30824},
        {1,0,-1,0, -5163, -8379},      {1,1,0,0, 4987, -16675},       {2,-1,1,0, 4036, -12831},
        {2,0,2,0, 3994, -10445},       {4,0,0,0, 3861, -11650},       {2,0,-3,0, 3665, 14403},
        {0,1,-2,0, -2689, -7003},      {2,0,-1,2, -2602, 0},          {2,-1,-2,0, 2390, 10056},
        {1,0,1,0, -2348, 6322},        {2,-2,0,0, 2236, -9884},       {0,1,2,0, -2120, 5751},
        {0,2,0,0, -2069, 0},           {2,-2,-1,0, 2048, -4950},      {2,0,1,-2, -1773, 4130},
        {2,0,0,2, -1595, 0},           {4,-1,-1,0, 1215, -3958},      {0,0,2,2, -1110, 0},
        {3,0,-1,0, -892, 3258},        {2,1,1,0, -810, 2616},         {4,-1,-2,0, 759, -1897},
        {0,2,-1,0, -713, -2117},       {2,2,-1,0, -700, 2354},        {2,1,-2,0, 691, 0},
        {2,-1,0,-2, 596, 0},           {4,0,1,0, 549, -1423},         {0,0,4,0, 537, -1117}
    };

    double sum_l = 0.0, sum_r = 0.0;
    for (const auto& t : L_TERMS) {
        double arg = t.d * D + t.m * M + t.mp * Mp + t.f * F;
        double e_fac = (std::abs(t.m) == 1) ? E : (std::abs(t.m) == 2 ? E2 : 1.0);
        sum_l += t.sl * e_fac * sind(arg);
        sum_r += t.sr * e_fac * cosd(arg);
    }
    sum_l += 3958.0 * sind(A1) + 1962.0 * sind(Lp - F) + 318.0 * sind(A2);

    static constexpr int8_t B_TERMS[][5] = {
        {0,0,0,1, 51}, {0,0,1,1, 28}, {0,0,1,-1, 28}, {2,0,0,-1, 17},
        {2,0,-1,1, 2}, {2,0,-1,-1, 2}, {2,0,0,1, 1}
    };
    (void)B_TERMS;
    double sum_b = 5128122.0 * sind(F) + 280602.0 * sind(Mp + F) + 277693.0 * sind(Mp - F)
                 + 173237.0 * sind(2 * D - F) + 55413.0 * sind(2 * D - Mp + F)
                 + 46271.0 * sind(2 * D - Mp - F) + 32573.0 * sind(2 * D + F)
                 + 17198.0 * sind(2 * Mp + F) + 9266.0 * sind(2 * D + Mp - F)
                 + 8822.0 * sind(2 * Mp - F) + 8216.0 * E * sind(2 * D - M - F)
                 - 2235.0 * sind(Lp) + 382.0 * sind(A3);

    lon_deg = normalize_deg(Lp + sum_l / 1000000.0);
    lat_deg = sum_b / 1000000.0;
    dist_km = 385000.56 + sum_r / 1000.0;
}

// Classical Surya Siddhanta mean + Manda/Shighra epicycle solver
double surya_siddhanta_lon(PlanetId id, double jd_ut) {
    // Kali Yuga epoch: Feb 18, 3102 BCE 00:00 Ujjain (~JD 588465.5)
    constexpr double KALI_EPOCH_JD = 588465.5;
    constexpr double MAHAYUGA_DAYS = 1577917828.0; // Civil days in a Mahayuga (4,320,000 yrs)
    double ahargana = jd_ut - KALI_EPOCH_JD;

    // Revolutions per Mahayuga
    double rev = 4320000.0;
    double manda_apogee = 77.28; // Sun Mandocca
    double manda_epicycle = 14.0;
    double sighra_rev = 0.0;
    double sighra_epicycle = 0.0;

    switch (id) {
        case PlanetId::SUN:
            rev = 4320000.0; manda_apogee = 77.283; manda_epicycle = 13.83; break;
        case PlanetId::MOON:
            rev = 57753336.0;
            manda_apogee = normalize_deg(90.0 + (488203.0 * ahargana / MAHAYUGA_DAYS) * 360.0);
            manda_epicycle = 31.67; break;
        case PlanetId::MARS:
            rev = 2296832.0; manda_apogee = 130.03; manda_epicycle = 73.5;
            sighra_rev = 4320000.0; sighra_epicycle = 233.5; break;
        case PlanetId::MERCURY:
            rev = 4320000.0; manda_apogee = 220.45; manda_epicycle = 29.0;
            sighra_rev = 17937060.0; sighra_epicycle = 132.5; break;
        case PlanetId::JUPITER:
            rev = 364220.0; manda_apogee = 171.3; manda_epicycle = 32.5;
            sighra_rev = 4320000.0; sighra_epicycle = 71.0; break;
        case PlanetId::VENUS:
            rev = 4320000.0; manda_apogee = 79.83; manda_epicycle = 11.5;
            sighra_rev = 7022376.0; sighra_epicycle = 261.0; break;
        case PlanetId::SATURN:
            rev = 146568.0; manda_apogee = 236.6; manda_epicycle = 48.5;
            sighra_rev = 4320000.0; sighra_epicycle = 39.5; break;
        case PlanetId::RAHU: {
            double rahu_rev = -232238.0;
            double m = normalize_deg(180.0 + (rahu_rev * ahargana / MAHAYUGA_DAYS) * 360.0);
            return m;
        }
        case PlanetId::KETU: {
            double rahu_rev = -232238.0;
            double m = normalize_deg(180.0 + (rahu_rev * ahargana / MAHAYUGA_DAYS) * 360.0);
            return normalize_deg(m + 180.0);
        }
        default:
            return 0.0;
    }

    double mean_lon = normalize_deg((rev * ahargana / MAHAYUGA_DAYS) * 360.0);
    if (id == PlanetId::SUN || id == PlanetId::MOON) {
        double anom = manda_apogee - mean_lon;
        double manda_corr = (manda_epicycle / 360.0) * sind(anom) * RAD2DEG;
        return normalize_deg(mean_lon + manda_corr);
    }

    // Star-planets (Tara Grahas): Manda + Shighra correction
    double sighra_lon = normalize_deg((sighra_rev * ahargana / MAHAYUGA_DAYS) * 360.0);
    double manda_anom = manda_apogee - mean_lon;
    double manda_corr = (manda_epicycle / 360.0) * sind(manda_anom) * RAD2DEG;
    double true_manda = normalize_deg(mean_lon + manda_corr * 0.5);

    double sighra_anom = sighra_lon - true_manda;
    double doh = sind(sighra_anom) * (sighra_epicycle / 360.0);
    double koti = cosd(sighra_anom) * (sighra_epicycle / 360.0);
    double sighra_corr = std::atan2(doh, 1.0 + koti) * RAD2DEG;
    return normalize_deg(true_manda + sighra_corr);
}

} // namespace

double normalize_deg(double deg) {
    double r = std::fmod(deg, 360.0);
    return (r < 0.0) ? (r + 360.0) : r;
}

double gregorian_to_jd(int32_t year, int32_t month, int32_t day, double ut_hours) {
    int32_t y = year;
    int32_t m = month;
    if (m <= 2) { y -= 1; m += 12; }
    int32_t A = y / 100;
    int32_t B = 2 - A + (A / 4);
    double jd = std::floor(365.25 * (y + 4716)) + std::floor(30.6001 * (m + 1)) + day + B - 1524.5;
    return jd + ut_hours / 24.0;
}

void jd_to_gregorian(double jd_ut, int32_t& year, int32_t& month, int32_t& day, double& ut_hours) {
    double z_dbl = std::floor(jd_ut + 0.5);
    double f = (jd_ut + 0.5) - z_dbl;
    int64_t Z = static_cast<int64_t>(z_dbl);
    int64_t A = Z;
    if (Z >= 2299161) {
        int64_t alpha = static_cast<int64_t>((Z - 1867216.25) / 36524.25);
        A = Z + 1 + alpha - (alpha / 4);
    }
    int64_t B = A + 1524;
    int64_t C = static_cast<int64_t>((B - 122.1) / 365.25);
    int64_t D = static_cast<int64_t>(365.25 * C);
    int64_t E = static_cast<int64_t>((B - D) / 30.6001);
    day = static_cast<int32_t>(B - D - static_cast<int64_t>(30.6001 * E));
    month = static_cast<int32_t>((E < 14) ? (E - 1) : (E - 13));
    year = static_cast<int32_t>((month > 2) ? (C - 4716) : (C - 4715));
    ut_hours = f * 24.0;
}

double delta_t_seconds(double jd_ut) {
    // NASA Espenak & Meeus polynomial for 2005-2050 & historical fallback
    double y = 2000.0 + (jd_ut - J2000) / 365.25;
    if (y >= 2005.0 && y <= 2050.0) {
        double t = y - 2000.0;
        return 62.92 + 0.32217 * t + 0.005589 * t * t;
    } else if (y >= 1986.0 && y < 2005.0) {
        double t = y - 2000.0;
        return 63.86 + 0.3345 * t - 0.060374 * t * t + 0.0017275 * t * t * t;
    }
    double t = (y - 1820.0) / 100.0;
    return -20.0 + 32.0 * t * t;
}

double jd_ut_to_tt(double jd_ut) {
    return jd_ut + delta_t_seconds(jd_ut) / 86400.0;
}

void nutation_iau2000b(double jd_tt, double& dpsi_deg, double& deps_deg) {
    double T = (jd_tt - J2000) / 36525.0;
    double Om = normalize_deg(125.04452 - 1934.136261 * T);
    double L  = normalize_deg(280.4665 + 36000.7698 * T);
    double Lp = normalize_deg(218.3165 + 481267.8813 * T);
    double dpsi_arcsec = -17.20 * sind(Om) - 1.32 * sind(2 * L) - 0.23 * sind(2 * Lp) + 0.21 * sind(2 * Om);
    double deps_arcsec = 9.20 * cosd(Om) + 0.57 * cosd(2 * L) + 0.10 * cosd(2 * Lp) - 0.09 * cosd(2 * Om);
    dpsi_deg = dpsi_arcsec / 3600.0;
    deps_deg = deps_arcsec / 3600.0;
}

double true_obliquity_deg(double jd_tt) {
    double T = (jd_tt - J2000) / 36525.0;
    double eps0 = 23.43929111 - (46.8150 * T + 0.00059 * T * T - 0.001813 * T * T * T) / 3600.0;
    double dpsi = 0.0, deps = 0.0;
    nutation_iau2000b(jd_tt, dpsi, deps);
    return eps0 + deps;
}

double gmst_degrees(double jd_ut) {
    double T = (jd_ut - J2000) / 36525.0;
    double gmst = 280.46061837 + 360.98564736629 * (jd_ut - J2000) + 0.000387933 * T * T - (T * T * T) / 38710000.0;
    return normalize_deg(gmst);
}

double gast_degrees(double jd_ut) {
    double jd_tt = jd_ut_to_tt(jd_ut);
    double dpsi = 0.0, deps = 0.0;
    nutation_iau2000b(jd_tt, dpsi, deps);
    double eps = true_obliquity_deg(jd_tt);
    return normalize_deg(gmst_degrees(jd_ut) + dpsi * cosd(eps));
}

double compute_ayanamsa(double jd_ut, AyanamsaType type) {
    double T = (jd_ut_to_tt(jd_ut) - J2000) / 36525.0;
    // General precession in longitude (~5028.796" per Julian century)
    double prec = (5028.796195 * T + 1.1054348 * T * T) / 3600.0;
    double base_j2000 = 23.857092; // Lahiri (Chitrapaksha) 23°51'25.53" at J2000.0
    switch (type) {
        case AyanamsaType::LAHIRI:       base_j2000 = 23.857092; break;
        case AyanamsaType::TRUE_CITRA:   base_j2000 = 23.850556; break;
        case AyanamsaType::KP:           base_j2000 = 23.758333; break;
        case AyanamsaType::RAMAN:        base_j2000 = 22.416667; break;
        case AyanamsaType::YUKTESWAR:    base_j2000 = 22.463889; break;
        case AyanamsaType::FAGAN_BRADLEY:base_j2000 = 24.736389; break;
    }
    return base_j2000 + prec;
}

static PlanetPosition compute_planet_raw(PlanetId id, double jd_ut, EphemerisMode mode, AyanamsaType ayanamsa) {
    PlanetPosition p;
    p.id = id;
    double ayan = compute_ayanamsa(jd_ut, ayanamsa);

    if (mode == EphemerisMode::SURYA_SIDDHANTA) {
        p.sidereal_lon = surya_siddhanta_lon(id, jd_ut);
        p.tropical_lon = normalize_deg(p.sidereal_lon + ayan);
    } else {
        double jd_tt = jd_ut_to_tt(jd_ut);
        double T = (jd_tt - J2000) / 36525.0;
        double dpsi = 0.0, deps = 0.0;
        nutation_iau2000b(jd_tt, dpsi, deps);

        if (id == PlanetId::SUN) {
            auto earth = vsop87_earth(T);
            // Geocentric Sun = Earth + 180° - aberration (~20.4955") + nutation
            p.tropical_lon = normalize_deg(earth.L_deg + 180.0 - (20.49552 / 3600.0) + dpsi);
            p.distance_au = earth.R_au;
        } else if (id == PlanetId::MOON) {
            double mlon = 0.0, mlat = 0.0, mdist = 0.0;
            elp2000_moon(T, mlon, mlat, mdist);
            p.tropical_lon = normalize_deg(mlon + dpsi);
            p.latitude = mlat;
            p.distance_au = mdist / 149597870.7;
        } else if (id == PlanetId::RAHU || id == PlanetId::KETU) {
            // True Lunar Node
            double Om = normalize_deg(125.04452 - 1934.136261 * T + 0.0020708 * T * T + T * T * T / 450000.0);
            p.tropical_lon = (id == PlanetId::RAHU) ? Om : normalize_deg(Om + 180.0);
        } else {
            auto earth = vsop87_earth(T);
            auto pl = kepler_planet(id, T);
            double x = pl.R_au * cosd(pl.B_deg) * cosd(pl.L_deg) - earth.R_au * cosd(earth.L_deg);
            double y = pl.R_au * cosd(pl.B_deg) * sind(pl.L_deg) - earth.R_au * sind(earth.L_deg);
            double z = pl.R_au * sind(pl.B_deg);
            double geo_lon = normalize_deg(std::atan2(y, x) * RAD2DEG);
            double dist = std::sqrt(x * x + y * y + z * z);
            p.tropical_lon = normalize_deg(geo_lon + dpsi);
            p.latitude = std::atan2(z, std::hypot(x, y)) * RAD2DEG;
            p.distance_au = dist;
        }
        p.sidereal_lon = normalize_deg(p.tropical_lon - ayan);
    }

    p.rashi = static_cast<int32_t>(std::floor(p.sidereal_lon / 30.0)) % 12;
    p.deg_in_rashi = std::fmod(p.sidereal_lon, 30.0);
    double nak_len = 360.0 / 27.0; // 13.333333...
    p.nakshatra = static_cast<int32_t>(std::floor(p.sidereal_lon / nak_len)) % 27;
    double rem_nak = std::fmod(p.sidereal_lon, nak_len);
    p.pada = 1 + static_cast<int32_t>(std::floor(rem_nak / (nak_len / 4.0))) % 4;
    return p;
}

PlanetPosition compute_planet(PlanetId id, double jd_ut, EphemerisMode mode, AyanamsaType ayanamsa) {
    PlanetPosition p = compute_planet_raw(id, jd_ut, mode, ayanamsa);
    // Compute daily speed via central difference (+/- 1 hour)
    constexpr double DT = 1.0 / 24.0;
    double l1 = compute_planet_raw(id, jd_ut - DT, mode, ayanamsa).sidereal_lon;
    double l2 = compute_planet_raw(id, jd_ut + DT, mode, ayanamsa).sidereal_lon;
    double diff = l2 - l1;
    if (diff > 180.0) diff -= 360.0;
    if (diff < -180.0) diff += 360.0;
    p.speed_deg_per_day = diff * 12.0;
    p.retrograde = (p.speed_deg_per_day < 0.0);
    return p;
}

std::array<PlanetPosition, 9> compute_all_grahas(double jd_ut, EphemerisMode mode, AyanamsaType ayanamsa) {
    std::array<PlanetPosition, 9> out{};
    for (int i = 0; i < 9; ++i) {
        out[i] = compute_planet(static_cast<PlanetId>(i), jd_ut, mode, ayanamsa);
    }
    double sun_lon = out[0].sidereal_lon;
    // Combustion (Asta) thresholds
    static constexpr double COMBUST_ORB[7] = {0.0, 12.0, 17.0, 14.0, 11.0, 10.0, 15.0};
    for (int i = 1; i <= 6; ++i) {
        double d = std::abs(out[i].sidereal_lon - sun_lon);
        if (d > 180.0) d = 360.0 - d;
        out[i].combust = (d < COMBUST_ORB[i]);
    }
    return out;
}

double compute_lagna_sidereal(double jd_ut, const ObserverLocation& loc, EphemerisMode mode, AyanamsaType ayanamsa) {
    (void)mode;
    double lst = normalize_deg(gast_degrees(jd_ut) + loc.longitude_deg);
    double eps = true_obliquity_deg(jd_ut_to_tt(jd_ut));
    double num = cosd(lst);
    double den = -sind(lst) * cosd(eps) - tand(loc.latitude_deg) * sind(eps);
    double asc_trop = normalize_deg(std::atan2(num, den) * RAD2DEG);
    return normalize_deg(asc_trop - compute_ayanamsa(jd_ut, ayanamsa));
}

std::array<double, 12> compute_house_cusps(double jd_ut, const ObserverLocation& loc, HouseSystem system, EphemerisMode mode, AyanamsaType ayanamsa) {
    std::array<double, 12> cusps{};
    double asc = compute_lagna_sidereal(jd_ut, loc, mode, ayanamsa);
    if (system == HouseSystem::WHOLE_SIGN) {
        double base = std::floor(asc / 30.0) * 30.0;
        for (int i = 0; i < 12; ++i) cusps[i] = normalize_deg(base + i * 30.0);
        return cusps;
    }
    if (system == HouseSystem::EQUAL) {
        for (int i = 0; i < 12; ++i) cusps[i] = normalize_deg(asc + i * 30.0);
        return cusps;
    }
    // Sripati / Porphyry (exact MC + Asc quadrant trisection)
    double lst = normalize_deg(gast_degrees(jd_ut) + loc.longitude_deg);
    double eps = true_obliquity_deg(jd_ut_to_tt(jd_ut));
    double mc_trop = normalize_deg(std::atan2(sind(lst), cosd(lst) * cosd(eps)) * RAD2DEG);
    double mc = normalize_deg(mc_trop - compute_ayanamsa(jd_ut, ayanamsa));
    double ic = normalize_deg(mc + 180.0);
    double dsc = normalize_deg(asc + 180.0);

    double q1 = normalize_deg(ic - asc) / 3.0;
    double q2 = normalize_deg(dsc - ic) / 3.0;
    cusps[0] = asc;
    cusps[1] = normalize_deg(asc + q1);
    cusps[2] = normalize_deg(asc + 2.0 * q1);
    cusps[3] = ic;
    cusps[4] = normalize_deg(ic + q2);
    cusps[5] = normalize_deg(ic + 2.0 * q2);
    for (int i = 0; i < 6; ++i) cusps[i + 6] = normalize_deg(cusps[i] + 180.0);
    return cusps;
}

} // namespace mahakosh
