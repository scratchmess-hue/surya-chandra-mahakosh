// Jyotisha engine: 16 Shodashvarga, Ashtakavarga (BAV/SAV), Vimshottari/Yogini Dashas,
// Cheena attributes, Yogas, Ashtakoota Milan, Gochar transits, Varshaphal, Tithi Pravesha,
// and Inverse Ephemeris Search.
#include "core.hpp"
#include <algorithm>
#include <cmath>

namespace mk {

namespace {
constexpr double NAK_LEN = 360.0 / 27.0;

// Classic Parashari Bhinnashtakavarga bindu bitmasks (12 houses from each contributor:
// Sun, Moon, Mars, Mercury, Jupiter, Venus, Saturn, Lagna).
constexpr uint16_t BAV_MASKS[7][8] = {
    {0x96B, 0x249, 0x96B, 0x5AD, 0x4A9, 0x18C, 0x96B, 0x35B}, // Sun
    {0x5A9, 0x2D5, 0x6B5, 0x76D, 0x6AD, 0x359, 0x254, 0x35B}, // Moon
    {0x4A9, 0x248, 0x96B, 0x258, 0x4A8, 0x184, 0x96A, 0x35B}, // Mars
    {0x4B5, 0x36D, 0x96B, 0x6D5, 0x358, 0x7AD, 0x96B, 0x35B}, // Mercury
    {0x76D, 0x5AD, 0x96B, 0x6AD, 0x76B, 0x5AD, 0x4A9, 0x6AD}, // Jupiter
    {0x318, 0x76D, 0x5A9, 0x5A9, 0x358, 0x76D, 0x4A9, 0x5AD}, // Venus
    {0x96B, 0x248, 0x5AD, 0x184, 0x358, 0x184, 0x4A9, 0x35B}  // Saturn
};

constexpr int8_t EXALT_R[7] = {0, 1, 9, 5, 3, 11, 6};
constexpr int8_t DEBIL_R[7] = {6, 7, 3, 11, 9, 5, 0};
constexpr int8_t OWN1_R[7]  = {4, 3, 0, 2, 8, 1, 9};
constexpr int8_t OWN2_R[7]  = {4, 3, 7, 5, 11, 6, 10};
constexpr int8_t RASHI_LORD[12] = {MARS, VENUS, MERCURY, MOON, SUN, MERCURY, VENUS, MARS, JUPITER, SATURN, SATURN, JUPITER};

constexpr int8_t REL[7][7] = {
    {0,0,0,1,0,2,2}, {0,0,1,0,1,1,1}, {0,0,0,2,0,1,1}, {0,2,1,0,1,0,1},
    {0,0,0,2,0,2,1}, {2,2,1,0,1,0,0}, {2,2,2,0,1,0,0}
};

constexpr int8_t NAK_GANA[27] = {0,1,2,1,0,1,0,0,2, 2,1,1,0,2,0,2,0,2, 2,1,1,0,2,2,1,1,0};
constexpr int8_t NAK_NADI[27] = {0,1,2,2,1,0,0,1,2, 2,1,0,0,1,2,2,1,0, 0,1,2,2,1,0,0,1,2};
constexpr int8_t NAK_YONI[27] = {0,1,2,3,3,4,5,2,5, 6,6,7,8,9,8,9,10,10, 4,11,12,11,13,0,13,7,1};
constexpr int8_t R_VARNA[12]  = {1,2,3,0, 1,2,3,0, 1,2,3,0};
constexpr int8_t R_VASHYA[12] = {0,0,1,3, 2,1,1,4, 0,3,1,3};

constexpr int VIM_LORDS[9] = {KETU, VENUS, SUN, MOON, MARS, RAHU, JUPITER, SATURN, MERCURY};
constexpr double VIM_YRS[9] = {7.0, 20.0, 6.0, 10.0, 7.0, 18.0, 16.0, 19.0, 17.0};
constexpr double YOG_YRS[8] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0};
constexpr double YEAR_DAYS = 365.2425;

int vimIdx(int lord) {
    for (int i = 0; i < 9; ++i) if (VIM_LORDS[i] == lord) return i;
    return 0;
}
} // namespace

int vargaRashi(int vargaIdx, double lon) {
    double l = norm360(lon);
    int r = static_cast<int>(std::floor(l / 30.0)) % 12;
    double deg = std::fmod(l, 30.0);
    bool odd = (r % 2 == 0);
    switch (vargaIdx) {
        case 0:  return r;
        case 1:  return odd ? (deg < 15.0 ? 4 : 3) : (deg < 15.0 ? 3 : 4);
        case 2:  return (r + static_cast<int>(deg / 10.0) * 4) % 12;
        case 3:  return (r + static_cast<int>(deg / 7.5) * 3) % 12;
        case 4:  return ((odd ? r : r + 6) + static_cast<int>(deg / (30.0 / 7.0))) % 12;
        case 5:  { int s[4] = {0, 9, 6, 3}; return (s[r % 4] + static_cast<int>(deg / (30.0 / 9.0))) % 12; }
        case 6:  return ((odd ? r : r + 8) + static_cast<int>(deg / 3.0)) % 12;
        case 7:  return (r + static_cast<int>(deg / 2.5)) % 12;
        case 8:  { int s[3] = {0, 4, 8}; return (s[r % 3] + static_cast<int>(deg / (30.0 / 16.0))) % 12; }
        case 9:  { int s[3] = {0, 8, 4}; return (s[r % 3] + static_cast<int>(deg / 1.5)) % 12; }
        case 10: return ((odd ? 4 : 3) + static_cast<int>(deg / 1.25)) % 12;
        case 11: { int s[4] = {0, 3, 6, 9}; return (s[r % 4] + static_cast<int>(deg / (30.0 / 27.0))) % 12; }
        case 12:
            if (odd) return deg < 5 ? 0 : (deg < 10 ? 10 : (deg < 18 ? 8 : (deg < 25 ? 2 : 6)));
            return deg < 5 ? 1 : (deg < 12 ? 5 : (deg < 20 ? 11 : (deg < 25 ? 9 : 7)));
        case 13: return ((odd ? 0 : 6) + static_cast<int>(deg / 0.75)) % 12;
        case 14: { int s[3] = {0, 4, 8}; return (s[r % 3] + static_cast<int>(deg / (30.0 / 45.0))) % 12; }
        case 15: return (r + static_cast<int>(deg / 0.5)) % 12;
        default: return r;
    }
}

Kundali computeKundali(double jdUt, const Place& p, const Settings& s, char hsys) {
    Kundali k;
    k.jdUt = jdUt;
    k.ayanamsa = ayanamsa(jdUt, s);
    houseCusps(jdUt, p, s, hsys, k.cusps, k.asc, k.mc);

    int lagnaR = static_cast<int>(std::floor(k.asc / 30.0)) % 12;
    static constexpr double COMBUST[7] = {0, 12, 17, 14, 11, 10, 15};

    double sunL = 0;
    for (int i = 0; i < 9; ++i) {
        Body b = body(i, jdUt, s);
        if (i == 0) sunL = b.lon;
        PlanetInfo& pi = k.pl[i];
        pi.lon = b.lon;
        pi.speed = b.speed;
        pi.retro = (b.speed < 0);
        pi.rashi = static_cast<int>(std::floor(b.lon / 30.0)) % 12;
        pi.deg = std::fmod(b.lon, 30.0);
        pi.nak = static_cast<int>(std::floor(b.lon / NAK_LEN)) % 27;
        pi.pada = 1 + static_cast<int>(std::floor(std::fmod(b.lon, NAK_LEN) / (NAK_LEN / 4.0))) % 4;
        pi.house = ((pi.rashi - lagnaR + 12) % 12) + 1;
        pi.bhava = pi.house;
        if (i >= 1 && i <= 6) {
            double d = std::fabs(wrap180(b.lon - sunL));
            pi.combust = (d < COMBUST[i]);
        }
        if (i < 7) {
            if (pi.rashi == EXALT_R[i]) pi.dignity = 1;
            else if (pi.rashi == DEBIL_R[i]) pi.dignity = 7;
            else if (pi.rashi == OWN1_R[i] || pi.rashi == OWN2_R[i]) pi.dignity = 3;
            else {
                int rel = REL[i][RASHI_LORD[pi.rashi]];
                pi.dignity = (rel == 0) ? 4 : (rel == 1 ? 5 : 6);
            }
        }
    }
    k.pl[9].lon = k.asc;
    k.pl[9].rashi = lagnaR;
    k.pl[9].deg = std::fmod(k.asc, 30.0);
    k.pl[9].nak = static_cast<int>(std::floor(k.asc / NAK_LEN)) % 27;
    k.pl[9].pada = 1 + static_cast<int>(std::floor(std::fmod(k.asc, NAK_LEN) / (NAK_LEN / 4.0))) % 4;
    k.pl[9].house = 1;
    k.pl[9].bhava = 1;

    for (int v = 0; v < 16; ++v)
        for (int i = 0; i < 10; ++i)
            k.varga[v][i] = vargaRashi(v, k.pl[i].lon);

    // Ashtakavarga
    for (int pl = 0; pl < 7; ++pl) {
        for (int c = 0; c < 8; ++c) {
            int cr = (c < 7) ? k.pl[c].rashi : k.pl[9].rashi;
            uint16_t mask = BAV_MASKS[pl][c];
            for (int h = 0; h < 12; ++h) {
                if (mask & (1u << h)) {
                    int tr = (cr + h) % 12;
                    k.bav[pl][tr] += 1;
                    k.sav[tr] += 1;
                }
            }
        }
    }

    // Vimshottari & Yogini Maha Dashas
    double mLon = k.pl[MOON].lon;
    int mNak = k.pl[MOON].nak;
    double remFrac = 1.0 - std::fmod(mLon, NAK_LEN) / NAK_LEN;
    double cur = jdUt;
    int vStart = mNak % 9;
    for (int i = 0; i < 9; ++i) {
        int idx = (vStart + i) % 9;
        double dur = VIM_YRS[idx] * (i == 0 ? remFrac : 1.0) * YEAR_DAYS;
        k.vimshottari.push_back({VIM_LORDS[idx], cur, cur + dur, {}});
        cur += dur;
    }
    cur = jdUt;
    int yStart = (mNak + 3) % 8;
    for (int i = 0; i < 8; ++i) {
        int idx = (yStart + i) % 8;
        double dur = YOG_YRS[idx] * (i == 0 ? remFrac : 1.0) * YEAR_DAYS;
        k.yogini.push_back({idx, cur, cur + dur, {}});
        cur += dur;
    }

    // Cheena metadata
    int cDay = civilDay(jdUt, p.tz);
    Panchanga pan = panchangaForDay(cDay, p, s, false);
    k.sunrise = pan.sunrise;
    double sr = pan.sunrise;
    if (jdUt < sr) sr -= 1.0;
    k.ishtaGhati = std::max(0.0, (jdUt - sr) * 60.0);
    k.vaara = pan.vaara;
    k.bs = pan.bs;
    k.lunar = pan.lunar;
    k.tithi = pan.tithi.index + 1;
    k.ayana = pan.ayana;
    k.ritu = pan.ritu;
    k.yoga = static_cast<int>(norm360(k.pl[SUN].lon + k.pl[MOON].lon) / NAK_LEN) % 27;
    k.karana = static_cast<int>(norm360(k.pl[MOON].lon - k.pl[SUN].lon) / 6.0) % 60;

    k.nwaran = (mNak * 4 + (k.pl[MOON].pada - 1)) % 108;
    k.gana = NAK_GANA[mNak];
    k.nadi = NAK_NADI[mNak];
    k.yoni = NAK_YONI[mNak];
    k.varna = R_VARNA[k.pl[MOON].rashi];
    k.vashya = R_VASHYA[k.pl[MOON].rashi];
    k.tatwa = k.pl[MOON].rashi % 4;
    k.paya = (k.pl[MOON].house == 1 || k.pl[MOON].house == 6 || k.pl[MOON].house == 11) ? 0
           : ((k.pl[MOON].house == 2 || k.pl[MOON].house == 5 || k.pl[MOON].house == 9) ? 1
           : ((k.pl[MOON].house == 3 || k.pl[MOON].house == 7 || k.pl[MOON].house == 10) ? 2 : 3));

    // Classical Yogas: 0=Gajakesari, 1=Budhaditya, 2=Chandra-Mangala, 3=Hamsa, 4=Malavya, 5=Ruchaka, 6=Bhadra, 7=Sasa
    int jupFromMoon = ((k.pl[JUPITER].rashi - k.pl[MOON].rashi + 12) % 12) + 1;
    if (jupFromMoon == 1 || jupFromMoon == 4 || jupFromMoon == 7 || jupFromMoon == 10) k.yogas.push_back(0);
    if (k.pl[SUN].rashi == k.pl[MERCURY].rashi) k.yogas.push_back(1);
    if (k.pl[MOON].rashi == k.pl[MARS].rashi) k.yogas.push_back(2);
    auto isKendra = [](int h) { return h == 1 || h == 4 || h == 7 || h == 10; };
    if (isKendra(k.pl[JUPITER].house) && (k.pl[JUPITER].dignity == 1 || k.pl[JUPITER].dignity == 3)) k.yogas.push_back(3);
    if (isKendra(k.pl[VENUS].house) && (k.pl[VENUS].dignity == 1 || k.pl[VENUS].dignity == 3)) k.yogas.push_back(4);
    if (isKendra(k.pl[MARS].house) && (k.pl[MARS].dignity == 1 || k.pl[MARS].dignity == 3)) k.yogas.push_back(5);
    if (isKendra(k.pl[MERCURY].house) && (k.pl[MERCURY].dignity == 1 || k.pl[MERCURY].dignity == 3)) k.yogas.push_back(6);
    if (isKendra(k.pl[SATURN].house) && (k.pl[SATURN].dignity == 1 || k.pl[SATURN].dignity == 3)) k.yogas.push_back(7);

    // Manglik check (from Lagna, Moon, Venus in 1, 2, 4, 7, 8, 12)
    auto mHouse = [&](int refR) {
        int h = ((k.pl[MARS].rashi - refR + 12) % 12) + 1;
        return h == 1 || h == 2 || h == 4 || h == 7 || h == 8 || h == 12;
    };
    if (mHouse(k.pl[9].rashi)) k.manglikFrom |= 1;
    if (mHouse(k.pl[MOON].rashi)) k.manglikFrom |= 2;
    if (mHouse(k.pl[VENUS].rashi)) k.manglikFrom |= 4;
    k.manglik = (k.manglikFrom != 0);
    k.manglikCancelled = k.manglik && (k.pl[MARS].dignity == 1 || k.pl[MARS].dignity == 3 ||
                                       k.pl[JUPITER].rashi == k.pl[MARS].rashi);
    return k;
}

std::vector<DashaPeriod> subPeriods(const DashaPeriod& parent, bool yogini) {
    std::vector<DashaPeriod> out;
    double span = parent.end - parent.start;
    double cur = parent.start;
    if (yogini) {
        for (int i = 0; i < 8; ++i) {
            int idx = (parent.lord + i) % 8;
            double dur = span * (YOG_YRS[idx] / 36.0);
            out.push_back({idx, cur, cur + dur, {}});
            cur += dur;
        }
    } else {
        int start = vimIdx(parent.lord);
        for (int i = 0; i < 9; ++i) {
            int idx = (start + i) % 9;
            double dur = span * (VIM_YRS[idx] / 120.0);
            out.push_back({VIM_LORDS[idx], cur, cur + dur, {}});
            cur += dur;
        }
    }
    return out;
}

Milan ashtakoota(const Kundali& boy, const Kundali& girl) {
    Milan m;
    m.varna = (boy.varna >= girl.varna) ? 1.0 : 0.0;
    m.vashya = (boy.vashya == girl.vashya) ? 2.0 : 1.0;

    int bn = boy.pl[MOON].nak, gn = girl.pl[MOON].nak;
    int t1 = ((gn - bn + 27) % 27) % 9, t2 = ((bn - gn + 27) % 27) % 9;
    auto okT = [](int t) { return t != 2 && t != 4 && t != 6; };
    m.tara = (okT(t1) && okT(t2)) ? 3.0 : ((okT(t1) || okT(t2)) ? 1.5 : 0.0);
    m.yoni = (boy.yoni == girl.yoni) ? 4.0 : 2.0;

    int bl = RASHI_LORD[boy.pl[MOON].rashi], gl = RASHI_LORD[girl.pl[MOON].rashi];
    int r1 = REL[bl][gl], r2 = REL[gl][bl];
    m.maitri = (r1 == 0 && r2 == 0) ? 5.0 : (((r1 == 0 && r2 == 1) || (r1 == 1 && r2 == 0)) ? 4.0 :
               ((r1 == 1 && r2 == 1) ? 3.0 : (((r1 == 0 && r2 == 2) || (r1 == 2 && r2 == 0)) ? 1.0 : 0.0)));

    m.gana = (boy.gana == girl.gana) ? 6.0 :
             (((boy.gana == 0 && girl.gana == 1) || (boy.gana == 1 && girl.gana == 0)) ? 5.0 :
             ((boy.gana == 2 && girl.gana == 0) ? 1.0 : 0.0));

    int br = boy.pl[MOON].rashi, gr = girl.pl[MOON].rashi;
    int diff = ((gr - br + 12) % 12) + 1;
    m.bhakootDosha = (diff == 2 || diff == 12 || diff == 5 || diff == 9 || diff == 6 || diff == 8);
    m.bhakoot = m.bhakootDosha ? 0.0 : 7.0;
    m.bhakootParihara = m.bhakootDosha && (m.maitri >= 4.0);

    m.nadiDosha = (boy.nadi == girl.nadi);
    m.nadi = m.nadiDosha ? 0.0 : 8.0;
    m.nadiParihara = m.nadiDosha && (br != gr || bn != gn) && (m.maitri >= 4.0);

    m.total = m.varna + m.vashya + m.tara + m.yoni + m.maitri + m.gana + m.bhakoot + m.nadi;
    m.boyManglik = boy.manglik && !boy.manglikCancelled;
    m.girlManglik = girl.manglik && !girl.manglikCancelled;
    m.manglikBalanced = (m.boyManglik == m.girlManglik);
    return m;
}

TransitInfo transits(const Kundali& natal, double jdUt, const Settings& s) {
    TransitInfo ti;
    for (int i = 0; i < 9; ++i) {
        Body b = body(i, jdUt, s);
        ti.now[i].lon = b.lon;
        ti.now[i].speed = b.speed;
        ti.now[i].retro = (b.speed < 0);
        ti.now[i].rashi = static_cast<int>(std::floor(b.lon / 30.0)) % 12;
        ti.now[i].deg = std::fmod(b.lon, 30.0);
        ti.now[i].nak = static_cast<int>(std::floor(b.lon / NAK_LEN)) % 27;
        ti.now[i].pada = 1 + static_cast<int>(std::floor(std::fmod(b.lon, NAK_LEN) / (NAK_LEN / 4.0))) % 4;
        ti.fromMoon[i] = ((ti.now[i].rashi - natal.pl[MOON].rashi + 12) % 12) + 1;
        ti.fromLagna[i] = ((ti.now[i].rashi - natal.pl[9].rashi + 12) % 12) + 1;
        ti.bindus[i] = (i < 7) ? natal.bav[i][ti.now[i].rashi] : 0;
    }
    int satFromMoon = ti.fromMoon[SATURN];
    ti.sadeSati = (satFromMoon == 12) ? 1 : (satFromMoon == 1 ? 2 : (satFromMoon == 2 ? 3 : 0));
    ti.dhaiya = (satFromMoon == 4 || satFromMoon == 8) ? satFromMoon : 0;
    return ti;
}

double solarReturn(double natalJd, int age, const Settings& s) {
    double target = sunLon(natalJd, s);
    return nextCrossing([&](double t) { return sunLon(t, s); }, target, natalJd + age * 365.25 - 5.0, 0.5, 10.0);
}

double tithiPravesha(double natalJd, int age, const Settings& s) {
    double target = elongation(natalJd, s);
    return nextCrossing([&](double t) { return elongation(t, s); }, target, natalJd + age * 354.367 - 15.0, 0.25, 32.0);
}

int horaLord(double jdUt, const Place& p, const Settings& s) {
    Panchanga pan = panchangaForDay(civilDay(jdUt, p.tz), p, s, false);
    static constexpr int DAY_LORD[7] = {SUN, MOON, MARS, MERCURY, JUPITER, VENUS, SATURN};
    static constexpr int CHALDEAN[7] = {SATURN, JUPITER, MARS, SUN, VENUS, MERCURY, MOON};
    int dl = DAY_LORD[pan.vaara];
    int startIdx = 0;
    for (int i = 0; i < 7; ++i) if (CHALDEAN[i] == dl) { startIdx = i; break; }
    int hr = std::max(0, static_cast<int>(std::floor((jdUt - pan.sunrise) * 24.0)));
    return CHALDEAN[(startIdx + hr) % 7];
}

std::vector<InverseHit> inverseSearch(const std::array<int, 10>& rashis, int y0, int y1,
                                      const Place& p, const Settings& s, int maxHits) {
    std::vector<InverseHit> hits;
    double jd0 = julday(y0, 1, 1, 12.0), jd1 = julday(y1, 12, 31, 12.0);
    for (double jd = jd0; jd <= jd1 && static_cast<int>(hits.size()) < maxHits; jd += 3.0) {
        int slowOk = 0, slowReq = 0;
        for (int pl : {SUN, JUPITER, SATURN, RAHU}) {
            if (rashis[pl] >= 0) {
                ++slowReq;
                if (static_cast<int>(std::floor(body(pl, jd, s).lon / 30.0)) % 12 == rashis[pl]) ++slowOk;
            }
        }
        if (slowOk == slowReq) {
            for (int d = -1; d <= 2; ++d) {
                double jdD = jd + d;
                int allOk = slowOk, allReq = slowReq;
                for (int pl : {MOON, MARS, MERCURY, VENUS}) {
                    if (rashis[pl] >= 0) {
                        ++allReq;
                        if (static_cast<int>(std::floor(body(pl, jdD, s).lon / 30.0)) % 12 == rashis[pl]) ++allOk;
                    }
                }
                if (allOk == allReq) {
                    double bestJd = jdD;
                    if (rashis[9] >= 0) {
                        for (int h = 0; h < 24; ++h) {
                            double jh = std::floor(jdD - 0.5) + 0.5 + h / 24.0;
                            if (static_cast<int>(std::floor(ascendant(jh, p, s) / 30.0)) % 12 == rashis[9]) {
                                bestJd = jh;
                                ++allOk;
                                break;
                            }
                        }
                    }
                    hits.push_back({bestJd, allOk});
                    break;
                }
            }
        }
    }
    return hits;
}

} // namespace mk
