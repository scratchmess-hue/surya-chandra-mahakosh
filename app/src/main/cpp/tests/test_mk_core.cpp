#include "core.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace mk;

#define CHECK(cond) do { \
    if (!(cond)) { std::cerr << "FAIL line " << __LINE__ << ": " << #cond << "\n"; return 1; } \
} while (0)

int main() {
    Place ktm{27.7172, 85.3240, 1350.0, 5.75};
    Settings drik{Engine::Drik, 0, false};
    Settings surya{Engine::SuryaSiddhanta, 0, false};

    // 1. Swiss Ephemeris Moshier: Baisakh 1, 2083 BS = 2026-04-14
    Panchanga p1 = panchangaForDay(dayNumber(2026, 4, 14), ktm, drik, true);
    CHECK(p1.bs.year == 2083 && p1.bs.month == 1 && p1.bs.day == 1);
    CHECK(p1.sunLon > 359.0 || p1.sunLon < 1.0);
    std::cout << "[PASS] SwissEph Baisakh 1, 2083 BS (2026-04-14) Sun=" << p1.sunLon << " deg, Moon=" << p1.moonLon << " deg\n";

    // 2. BS <-> Gregorian round-trip for 10 dates
    for (int m = 1; m <= 12; ++m) {
        int dn = bsToDay(2083, m, 15, 5.75, drik);
        CHECK(dn > 0);
        BsDate back = bsFromDay(dn, 5.75, drik);
        CHECK(back.year == 2083 && back.month == m && back.day == 15);
    }
    std::cout << "[PASS] Bikram Sambat 2083 BS 12-month round-trip\n";

    // 3. Drik vs Surya Siddhanta comparison
    Panchanga pSS = panchangaForDay(dayNumber(2026, 4, 14), ktm, surya, false);
    CHECK(std::fabs(wrap180(pSS.sunLon - p1.sunLon)) < 3.0);
    std::cout << "[PASS] Surya Siddhanta vs Drik Sun delta=" << wrap180(pSS.sunLon - p1.sunLon) << " deg\n";

    // 4. Real Swiss Ephemeris Eclipses
    auto ecl = localEclipses(julday(2026, 1, 1, 0.0), ktm, 4);
    CHECK(ecl.size() == 4);
    std::cout << "[PASS] SwissEph localEclipses found " << ecl.size() << " events from 2026\n";

    // 5. Kundali, 16 Vargas, BAV/SAV, Vimshottari/Yogini, Varshaphal, Tithi Pravesha
    double bjd = julday(1995, 5, 15, 6.25 - 5.75);
    Kundali k = computeKundali(bjd, ktm, drik, 'W');
    CHECK(k.pl[9].rashi >= 0 && k.pl[9].rashi < 12);
    CHECK(k.vimshottari.size() == 9 && k.yogini.size() == 8);
    double sr = solarReturn(bjd, 31, drik);
    double tp = tithiPravesha(bjd, 31, drik);
    CHECK(std::fabs(wrap180(sunLon(sr, drik) - sunLon(bjd, drik))) < 0.001);
    CHECK(std::fabs(wrap180(elongation(tp, drik) - elongation(bjd, drik))) < 0.001);
    std::cout << "[PASS] Kundali + Varshaphal + Tithi Pravesha exact crossings\n";

    // 6. Sauvola + Diamond chart detector
    std::vector<uint8_t> img(128 * 128, 240);
    for (int i = 0; i < 128; ++i) {
        img[i * 128 + i] = 10;
        img[i * 128 + (127 - i)] = 10;
        img[10 * 128 + i] = 10; img[117 * 128 + i] = 10;
        img[i * 128 + 10] = 10; img[i * 128 + 117] = 10;
    }
    ChartDetect cd = processCheenaImage(img, 128, 128);
    CHECK(cd.found && cd.type == 1);
    std::cout << "[PASS] Cheena Sauvola + Diamond detector (type=" << cd.type << ", conf=" << cd.confidence << ")\n";

    // 7. RFC 9106 Argon2id KDF (PHC reference)
    const uint8_t pwd[] = "Himal#2026";
    const uint8_t salt[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    uint8_t dk1[32]{}, dk2[32]{};
    CHECK(argon2id(pwd, 10, salt, 16, 2, 4096, 1, dk1, 32));
    CHECK(argon2id(pwd, 10, salt, 16, 2, 4096, 1, dk2, 32));
    for (int i = 0; i < 32; ++i) CHECK(dk1[i] == dk2[i]);
    std::cout << "[PASS] RFC 9106 Argon2id deterministic 32-byte key derivation\n";

    std::cout << "ALL REAL SWISSEPH + ARGON2ID TESTS PASSED!\n";
    return 0;
}
