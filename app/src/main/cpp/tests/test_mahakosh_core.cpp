#include "ephemeris_engine.hpp"
#include "solar_lunar_calendar.hpp"
#include "panchanga_eclipses.hpp"
#include "kundali_varga.hpp"
#include "shadbala_ashtakavarga.hpp"
#include "dasha_returns.hpp"
#include "compatibility_muhurta.hpp"
#include "wmm_vastu.hpp"
#include "cheena_cv_parser.hpp"
#include "vault_crypto.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

using namespace mahakosh;

#define ASSERT_TRUE(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAIL at line " << __LINE__ << ": " << #cond << "\n"; \
        return 1; \
    } \
} while (0)

int main() {
    ObserverLocation ktm{27.7172, 85.3240, 1350.0, 5.75};

    // 1. Mesha Sankranti / Baisakh 1, 2083 BS (2026-04-14)
    auto p_baisakh1 = compute_daily_panchanga(2026, 4, 14, ktm, EphemerisMode::DRIK_GANITA, AyanamsaType::LAHIRI);
    ASSERT_TRUE(p_baisakh1.bs.year == 2083);
    ASSERT_TRUE(p_baisakh1.bs.month == 1);
    ASSERT_TRUE(p_baisakh1.bs.day == 1);
    ASSERT_TRUE(p_baisakh1.bs.from_table);
    ASSERT_TRUE(p_baisakh1.dinamana_hours > 12.0 && p_baisakh1.dinamana_hours < 13.5);
    std::cout << "[PASS] Baisakh 1, 2083 BS (2026-04-14) Sun=" << p_baisakh1.sun_sidereal_lon << " deg, Dinamana=" << p_baisakh1.dinamana_hours << "h\n";

    // 2. Compare Drik Ganita vs Surya Siddhanta on same date
    auto p_ss = compute_daily_panchanga(2026, 4, 14, ktm, EphemerisMode::SURYA_SIDDHANTA, AyanamsaType::LAHIRI);
    ASSERT_TRUE(std::abs(p_ss.sun_sidereal_lon - p_baisakh1.sun_sidereal_lon) < 5.0);
    std::cout << "[PASS] Drik vs Surya Siddhanta Sun delta=" << (p_ss.sun_sidereal_lon - p_baisakh1.sun_sidereal_lon) << " deg\n";

    // 3. Nepal Sambat Lunar New Year (Kachhala Thwa 1, 1147 NS around Nov 2026)
    auto p_ns = compute_daily_panchanga(2026, 11, 10, ktm);
    ASSERT_TRUE(p_ns.ns_lunar.month == 1);
    ASSERT_TRUE(p_ns.ns_lunar.paksha == 0);
    std::cout << "[PASS] Nepal Sambat Lunar: NS " << p_ns.ns_lunar.year << " Month=" << p_ns.ns_lunar.month << " Tithi=" << p_ns.ns_lunar.tithi << "\n";

    // 4. Kundali, 16 Shodashvargas, Shadbala & Vimshottari/Yogini Dashas
    double birth_jd = gregorian_to_jd(1995, 5, 15, 6.25 - 5.75);
    auto chart = compute_kundali(birth_jd, ktm);
    ASSERT_TRUE(chart.lagna_sidereal >= 0.0 && chart.lagna_sidereal < 360.0);
    ASSERT_TRUE(!chart.nwaran_syllable.empty());
    auto sb = compute_shadbala_and_ashtakavarga(chart);
    for (int i = 0; i < 7; ++i) ASSERT_TRUE(sb.total_rupas[i] > 2.0);
    auto vim = compute_vimshottari_maha(birth_jd, chart.planets[1].sidereal_lon);
    ASSERT_TRUE(vim.size() == 9);
    auto yog = compute_yogini_maha(birth_jd, chart.planets[1].sidereal_lon);
    ASSERT_TRUE(yog.size() == 8);
    std::cout << "[PASS] Kundali Lagna=" << chart.lagna_sidereal << ", Nwaran=" << chart.nwaran_syllable << ", Sun Shadbala=" << sb.total_rupas[0] << " Rupas\n";

    // 5. Varshaphal & Tithi Pravesha
    double varsha_jd = find_varshaphal_jd(birth_jd, 31);
    ASSERT_TRUE(std::abs((varsha_jd - birth_jd) - 31 * 365.256) < 2.0);
    double tp_jd = find_tithi_pravesha_jd(birth_jd, 31);
    ASSERT_TRUE(tp_jd > birth_jd);
    std::cout << "[PASS] Varshaphal & Tithi Pravesha verified\n";

    // 6. Eclipses in 2026
    auto eclipses = find_eclipses_in_year(2026, ktm);
    ASSERT_TRUE(!eclipses.empty());
    std::cout << "[PASS] Found " << eclipses.size() << " eclipses in 2026\n";

    // 7. Ashtakoota Milan & WMM Vastu
    auto chart2 = compute_kundali(birth_jd + 900.0, ktm);
    auto milan = compute_ashtakoota_milan(chart, chart2);
    ASSERT_TRUE(milan.total >= 0.0 && milan.total <= 36.0);
    auto vastu = compute_vastu_magnetic(ktm.latitude_deg, ktm.longitude_deg, ktm.elevation_m, 2026.9, 45.0);
    ASSERT_TRUE(vastu.total_intensity_nt > 30000.0);
    std::cout << "[PASS] Ashtakoota=" << milan.total << "/36, WMM Kathmandu F=" << vastu.total_intensity_nt << " nT, Decl=" << vastu.declination_deg << " deg\n";

    // 8. Argon2id + AES-256-GCM .spvault round-trip & tamper detection
    std::string secret_json = "{\"name\":\"Aarav Sharma\",\"bs\":\"2052-02-01\",\"lagna\":2}";
    std::vector<uint8_t> pt(secret_json.begin(), secret_json.end());
    std::array<uint8_t, 16> salt{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    std::array<uint8_t, 12> nonce{9,8,7,6,5,4,3,2,1,0,11,12};
    auto blob = encrypt_spvault(pt, "StrongHimalPass#2026", salt, nonce);
    std::vector<uint8_t> dec;
    ASSERT_TRUE(decrypt_spvault(blob, "StrongHimalPass#2026", dec));
    ASSERT_TRUE(dec == pt);
    // Tamper 1 bit -> must fail authentication
    blob[35] ^= 0x01;
    ASSERT_TRUE(!decrypt_spvault(blob, "StrongHimalPass#2026", dec));
    std::cout << "[PASS] Argon2id + AES-256-GCM .spvault encryption & tamper detection\n";

    std::cout << "ALL C++20 CORE TESTS PASSED!\n";
    return 0;
}
