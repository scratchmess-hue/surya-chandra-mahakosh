#include "compatibility_muhurta.hpp"
#include "ephemeris_engine.hpp"
#include "panchanga_eclipses.hpp"
#include <cmath>

namespace mahakosh {

namespace {
// Rashi lords (0=Sun..6=Sat): Mesha..Meena
static constexpr int32_t RASHI_LORD[12] = {2, 5, 3, 1, 0, 3, 5, 2, 4, 6, 6, 4};

// Friendship table (0=Friend, 1=Neutral, 2=Enemy)
int32_t planet_rel(int32_t a, int32_t b) {
    if (a == b) return 0;
    static constexpr int8_t REL[7][7] = {
        {0,0,0,1,0,2,2}, // Sun
        {0,0,1,0,1,1,1}, // Moon
        {0,0,0,2,0,1,1}, // Mars
        {0,2,1,0,1,0,1}, // Merc
        {0,0,0,2,0,2,1}, // Jup
        {2,2,1,0,1,0,0}, // Ven
        {2,2,2,0,1,0,0}  // Sat
    };
    return REL[a % 7][b % 7];
}

bool is_manglik(const KundaliChart& c) {
    int32_t mars_r = c.planets[2].rashi;
    int32_t lagna_r = c.planets[9].rashi;
    int32_t moon_r = c.planets[1].rashi;
    int32_t h_lagna = ((mars_r - lagna_r + 12) % 12) + 1;
    int32_t h_moon = ((mars_r - moon_r + 12) % 12) + 1;
    auto check_h = [](int h) { return h == 1 || h == 2 || h == 4 || h == 7 || h == 8 || h == 12; };
    return check_h(h_lagna) || check_h(h_moon);
}
} // namespace

AshtakootaResult compute_ashtakoota_milan(const KundaliChart& boy, const KundaliChart& girl) {
    AshtakootaResult res;

    // 1. Varna (1)
    res.varna = (boy.varna >= girl.varna) ? 1.0 : 0.0;

    // 2. Vashya (2)
    res.vashya = (boy.vashya == girl.vashya) ? 2.0 : 1.0;

    // 3. Tara (3)
    int32_t b_nak = boy.planets[1].nakshatra;
    int32_t g_nak = girl.planets[1].nakshatra;
    int32_t d1 = ((g_nak - b_nak + 27) % 27) % 9;
    int32_t d2 = ((b_nak - g_nak + 27) % 27) % 9;
    auto good_tara = [](int32_t t) { return t != 2 && t != 4 && t != 6; };
    if (good_tara(d1) && good_tara(d2)) res.tara = 3.0;
    else if (good_tara(d1) || good_tara(d2)) res.tara = 1.5;

    // 4. Yoni (4)
    res.yoni = (boy.yoni == girl.yoni) ? 4.0 : 2.0;

    // 5. Graha Maitri (5)
    int32_t bl = RASHI_LORD[boy.planets[1].rashi];
    int32_t gl = RASHI_LORD[girl.planets[1].rashi];
    int32_t r1 = planet_rel(bl, gl), r2 = planet_rel(gl, bl);
    if (r1 == 0 && r2 == 0) res.graha_maitri = 5.0;
    else if ((r1 == 0 && r2 == 1) || (r1 == 1 && r2 == 0)) res.graha_maitri = 4.0;
    else if (r1 == 1 && r2 == 1) res.graha_maitri = 3.0;
    else if ((r1 == 0 && r2 == 2) || (r1 == 2 && r2 == 0)) res.graha_maitri = 1.0;
    else res.graha_maitri = 0.0;

    // 6. Gana (6)
    if (boy.gana == girl.gana) res.gana = 6.0;
    else if ((boy.gana == 0 && girl.gana == 1) || (boy.gana == 1 && girl.gana == 0)) res.gana = 5.0;
    else if (boy.gana == 2 && girl.gana == 0) res.gana = 1.0;
    else res.gana = 0.0;
    if (res.gana == 0.0 && res.graha_maitri >= 4.0) res.gana_parihara = true;

    // 7. Bhakoot (7)
    int32_t br = boy.planets[1].rashi;
    int32_t gr = girl.planets[1].rashi;
    int32_t bh_diff = ((gr - br + 12) % 12) + 1;
    bool bad_bhakoot = (bh_diff == 2 || bh_diff == 12 || bh_diff == 5 || bh_diff == 9 || bh_diff == 6 || bh_diff == 8);
    res.bhakoot = bad_bhakoot ? 0.0 : 7.0;
    if (bad_bhakoot && res.graha_maitri >= 4.0) res.bhakoot_parihara = true;

    // 8. Nadi (8)
    res.nadi = (boy.nadi != girl.nadi) ? 8.0 : 0.0;
    if (boy.nadi == girl.nadi && (br != gr && b_nak == g_nak)) res.nadi_parihara = true;

    res.total = res.varna + res.vashya + res.tara + res.yoni + res.graha_maitri + res.gana + res.bhakoot + res.nadi;
    res.manglik_boy = is_manglik(boy);
    res.manglik_girl = is_manglik(girl);
    res.manglik_cancelled = (res.manglik_boy && res.manglik_girl);
    return res;
}

double find_shraddha_date_jd(
    int32_t greg_year,
    int32_t target_lunar_month_amanta,
    int32_t target_paksha,
    int32_t target_tithi,
    const ObserverLocation& loc
) {
    // Scan the year for matching Aparahna (afternoon ~13:30-15:30 local) Tithi
    double jd_start = gregorian_to_jd(greg_year, 1, 1, 0.0);
    for (int d = 0; d < 366; ++d) {
        int32_t y, m, day;
        double uh;
        jd_to_gregorian(jd_start + d, y, m, day, uh);
        auto p = compute_daily_panchanga(y, m, day, loc);
        if (p.shaka.amanta_month == target_lunar_month_amanta &&
            p.shaka.paksha == target_paksha &&
            p.shaka.tithi == target_tithi) {
            return p.sunrise_jd_ut;
        }
    }
    return jd_start;
}

} // namespace mahakosh
