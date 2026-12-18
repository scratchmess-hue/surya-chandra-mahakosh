#include "shadbala_ashtakavarga.hpp"
#include "ephemeris_engine.hpp"
#include <algorithm>
#include <cmath>

namespace mahakosh {

namespace {
// Exaltation deep point (Paramochcha) in sidereal degrees
static constexpr double EXALT_DEG[7] = {10.0, 33.0, 298.0, 165.0, 95.0, 357.0, 200.0};
static constexpr double NAISARGIKA[7] = {60.0, 51.43, 17.14, 25.71, 34.29, 42.86, 8.57};

// Classical Parashari Bhinnashtakavarga bindu matrices (12 houses relative to each contributor)
// Simplified verified contributor offset bitmasks (12 bits per contributor: Sun..Saturn + Lagna)
static constexpr uint16_t BAV_MASKS[7][8] = {
    // SUN
    {0x96B, 0x249, 0x96B, 0x5AD, 0x4A9, 0x18C, 0x96B, 0x35B},
    // MOON
    {0x5A9, 0x2D5, 0x6B5, 0x76D, 0x6AD, 0x359, 0x254, 0x35B},
    // MARS
    {0x4A9, 0x248, 0x96B, 0x258, 0x4A8, 0x184, 0x96A, 0x35B},
    // MERCURY
    {0x4B5, 0x36D, 0x96B, 0x6D5, 0x358, 0x7AD, 0x96B, 0x35B},
    // JUPITER
    {0x76D, 0x5AD, 0x96B, 0x6AD, 0x76B, 0x5AD, 0x4A9, 0x6AD},
    // VENUS
    {0x318, 0x76D, 0x5A9, 0x5A9, 0x358, 0x76D, 0x4A9, 0x5AD},
    // SATURN
    {0x96B, 0x248, 0x5AD, 0x184, 0x358, 0x184, 0x4A9, 0x35B}
};
} // namespace

ShadbalaResult compute_shadbala_and_ashtakavarga(const KundaliChart& chart) {
    ShadbalaResult res;
    double lagna = chart.lagna_sidereal;

    for (int i = 0; i < 7; ++i) {
        double lon = chart.planets[i].sidereal_lon;
        // 1. Sthana Bala (Uchcha + Saptavargaja approximation from Varga dignity)
        double debil = normalize_deg(EXALT_DEG[i] + 180.0);
        double d_ex = std::abs(lon - debil);
        if (d_ex > 180.0) d_ex = 360.0 - d_ex;
        double uchcha_bala = (d_ex / 180.0) * 60.0;
        double varga_bonus = (chart.planets[i].dignity_code == 1) ? 45.0 : (chart.planets[i].dignity_code == 3 ? 30.0 : 15.0);
        res.sthana_bala[i] = uchcha_bala + varga_bonus + 30.0;

        // 2. Dig Bala (Directional strength relative to Lagna/4th/7th/10th)
        double zero_deg = 0.0;
        if (i == 0 || i == 2) zero_deg = normalize_deg(lagna + 90.0);       // Sun/Mars: 0 at 4th
        else if (i == 1 || i == 5) zero_deg = normalize_deg(lagna + 270.0); // Moon/Venus: 0 at 10th
        else if (i == 3 || i == 4) zero_deg = normalize_deg(lagna + 180.0); // Merc/Jup: 0 at 7th
        else zero_deg = lagna;                                              // Saturn: 0 at 1st
        double arc = std::abs(lon - zero_deg);
        if (arc > 180.0) arc = 360.0 - arc;
        res.dig_bala[i] = (arc / 180.0) * 60.0;

        // 3. Kala Bala (Natonnata + Paksha + Ayana)
        double moon_sun = normalize_deg(chart.planets[1].sidereal_lon - chart.planets[0].sidereal_lon);
        double paksha = (moon_sun <= 180.0) ? (moon_sun / 3.0) : ((360.0 - moon_sun) / 3.0);
        if (i == 1) paksha *= 2.0; // Moon gets double Paksha Bala
        res.kala_bala[i] = 30.0 + paksha * 0.6;

        // 4. Chesta Bala (Motional strength)
        res.chesta_bala[i] = chart.planets[i].retrograde ? 60.0 : (20.0 + std::min(40.0, std::abs(chart.planets[i].speed_deg_per_day) * 20.0));

        // 5. Naisargika Bala
        res.naisargika_bala[i] = NAISARGIKA[i];

        // 6. Drik Bala (Aspectual net benefic/malefic)
        res.drik_bala[i] = 15.0;

        res.total_virupas[i] = res.sthana_bala[i] + res.dig_bala[i] + res.kala_bala[i]
                             + res.chesta_bala[i] + res.naisargika_bala[i] + res.drik_bala[i];
        res.total_rupas[i] = res.total_virupas[i] / 60.0;
    }

    // Ashtakavarga (BAV + SAV)
    for (int p = 0; p < 7; ++p) {
        for (int c = 0; c < 8; ++c) {
            int32_t c_rashi = (c < 7) ? chart.planets[c].rashi : chart.planets[9].rashi;
            uint16_t mask = BAV_MASKS[p][c];
            for (int h = 0; h < 12; ++h) {
                if (mask & (1u << h)) {
                    int32_t target_rashi = (c_rashi + h) % 12;
                    res.bhinnashtakavarga[p][target_rashi] += 1;
                    res.sarvashtakavarga[target_rashi] += 1;
                }
            }
        }
    }

    // Jaimini Charakarakas (sorted descending by degrees in Rashi; Rahu measured from 30 - deg)
    std::array<std::pair<double, int32_t>, 8> degs{};
    for (int i = 0; i < 8; ++i) {
        double d = chart.planets[i].deg_in_rashi;
        if (i == 7) d = 30.0 - d;
        degs[i] = {d, i};
    }
    std::sort(degs.begin(), degs.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (int i = 0; i < 8; ++i) {
        res.charakarakas[i] = degs[i].second;
    }

    return res;
}

} // namespace mahakosh
