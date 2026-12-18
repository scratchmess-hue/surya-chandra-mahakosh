#include "wmm_vastu.hpp"
#include "ephemeris_engine.hpp"
#include <cmath>

namespace mahakosh {

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double DEG2RAD = PI / 180.0;
constexpr double RAD2DEG = 180.0 / PI;
} // namespace

VastuMagneticResult compute_vastu_magnetic(
    double latitude_deg,
    double longitude_deg,
    double elevation_m,
    double decimal_year,
    double raw_magnetic_azimuth_deg
) {
    // Offline WMM2025 Dipole + Quadrupole geomagnetic spherical harmonic model
    // Main dipole Gauss coefficients at 2025.0 (nT) + secular variation
    double dt = decimal_year - 2025.0;
    double g10 = -29350.0 + 12.6 * dt;
    double g11 = -1410.3 + 9.7 * dt;
    double h11 = 4545.5 - 21.5 * dt;
    double g20 = -2556.2 - 11.6 * dt;
    double g21 = 2951.1 - 5.0 * dt;
    double h21 = -3133.6 - 29.5 * dt;

    double phi = latitude_deg * DEG2RAD;
    double lam = longitude_deg * DEG2RAD;
    double theta = (PI / 2.0) - phi; // colatitude
    double r_ratio = 6371.2 / (6371.2 + elevation_m / 1000.0);
    double r3 = r_ratio * r_ratio * r_ratio;
    double r4 = r3 * r_ratio;

    double ct = std::cos(theta);
    double st = std::sin(theta);

    // North (X), East (Y), Down (Z) components in nT
    double X = r3 * (-g10 * st + (g11 * std::cos(lam) + h11 * std::sin(lam)) * ct)
             + r4 * (-3.0 * g20 * st * ct + (g21 * std::cos(lam) + h21 * std::sin(lam)) * (2.0 * ct * ct - 1.0));
    double Y = r3 * (g11 * std::sin(lam) - h11 * std::cos(lam))
             + r4 * ((g21 * std::sin(lam) - h21 * std::cos(lam)) * ct * std::sqrt(3.0));
    double Z = r3 * (2.0 * g10 * ct + 2.0 * (g11 * std::cos(lam) + h11 * std::sin(lam)) * st);

    double H = std::hypot(X, Y);
    double decl = std::atan2(Y, X) * RAD2DEG;
    double incl = std::atan2(Z, H) * RAD2DEG;
    double F = std::hypot(H, Z);
    double true_b = normalize_deg(raw_magnetic_azimuth_deg + decl);

    static constexpr const char* ZONES[8] = {
        "North (Kuber - Wealth)",
        "North-East (Ishan - Puja/Sacred)",
        "East (Indra - Sunrise/Health)",
        "South-East (Agni - Kitchen)",
        "South (Yama - Rest)",
        "South-West (Nairutya - Master/Storage)",
        "West (Varuna - Dining/Study)",
        "North-West (Vayu - Guest/Movement)"
    };
    int32_t z_idx = static_cast<int32_t>(std::floor(normalize_deg(true_b + 22.5) / 45.0)) % 8;

    return {decl, incl, F, true_b, ZONES[z_idx]};
}

} // namespace mahakosh
