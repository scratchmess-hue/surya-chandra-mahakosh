// Calendars: Bikram Sambat (solar), Chandramana (Amanta/Purnimanta), Nepal Sambat,
// Shaka, daily Panchanga, Muhurta windows, festival rules and eclipses.
#include "core.hpp"

extern "C" {
#include "swephexp.h"
}

#include <cmath>

namespace mk {

namespace {
double toUtMidnight(int dayNum, double tz) { return dayNum - 0.5 - tz / 24.0; }

AngleFn sunFn(const Settings& s) { return [s](double t) { return sunLon(t, s); }; }
AngleFn moonFn(const Settings& s) { return [s](double t) { return moonLon(t, s); }; }
AngleFn elongFn(const Settings& s) { return [s](double t) { return elongation(t, s); }; }
AngleFn yogaFn(const Settings& s) { return [s](double t) { return norm360(sunLon(t, s) + moonLon(t, s)); }; }

constexpr double NAK = 360.0 / 27.0;

// Festival codes (index shared with the Kotlin UI).
enum Fest : int {
    F_NEW_YEAR = 0, F_MAGHE_SANKRANTI, F_SHRAWAN_SANKRANTI, F_GHATASTHAPANA, F_VIJAYA_DASHAMI,
    F_KOJAGRAT, F_LAXMI_PUJA, F_MHA_PUJA, F_BHAI_TIKA, F_CHHATH, F_HARIBODHINI, F_TEEJ,
    F_RISHI_PANCHAMI, F_JANAI_PURNIMA, F_GAI_JATRA, F_JANMASHTAMI, F_KUSHE_AUNSI, F_NAG_PANCHAMI,
    F_SHIVARATRI, F_BASANTA_PANCHAMI, F_FAGU_PURNIMA, F_RAM_NAVAMI, F_MATA_TIRTHA, F_BUDDHA_JAYANTI,
    F_GURU_PURNIMA, F_EKADASHI, F_PURNIMA, F_AUNSI, F_HARISHAYANI
};
struct LunarRule { int code, amanta, tithi; };
constexpr LunarRule LUNAR_RULES[] = {
    {F_GHATASTHAPANA, 7, 1}, {F_VIJAYA_DASHAMI, 7, 10}, {F_KOJAGRAT, 7, 15}, {F_LAXMI_PUJA, 7, 30},
    {F_MHA_PUJA, 8, 1}, {F_BHAI_TIKA, 8, 2}, {F_CHHATH, 8, 6}, {F_HARIBODHINI, 8, 11},
    {F_TEEJ, 6, 3}, {F_RISHI_PANCHAMI, 6, 5}, {F_JANAI_PURNIMA, 5, 15}, {F_GAI_JATRA, 5, 16},
    {F_JANMASHTAMI, 5, 23}, {F_KUSHE_AUNSI, 5, 30}, {F_NAG_PANCHAMI, 5, 5}, {F_SHIVARATRI, 11, 29},
    {F_BASANTA_PANCHAMI, 11, 5}, {F_FAGU_PURNIMA, 12, 15}, {F_RAM_NAVAMI, 1, 9}, {F_MATA_TIRTHA, 1, 30},
    {F_BUDDHA_JAYANTI, 2, 15}, {F_GURU_PURNIMA, 4, 15}, {F_HARISHAYANI, 4, 11},
};

void addLunarFestivals(std::vector<int>& out, int amanta, bool adhika, int tithi) {
    if (tithi == 11 || tithi == 26) out.push_back(F_EKADASHI);
    if (tithi == 15) out.push_back(F_PURNIMA);
    if (tithi == 30) out.push_back(F_AUNSI);
    if (adhika) return;  // no festivals are observed in an Adhika (Malamasa) month
    for (const auto& r : LUNAR_RULES)
        if (r.amanta == amanta && r.tithi == tithi) out.push_back(r.code);
}
} // namespace

// ----------------------------------------------------------- Bikram Sambat
BsDate bsFromDay(int dayNum, double tz, const Settings& s) {
    auto sun = sunFn(s);
    double endOfDayUt = toUtMidnight(dayNum + 1, tz);
    int r = static_cast<int>(std::floor(sunLon(endOfDayUt, s) / 30.0)) % 12;
    double sk = prevCrossing(sun, r * 30.0, endOfDayUt, 1.0, 40.0);
    double skNext = nextCrossing(sun, ((r + 1) % 12) * 30.0, sk + 20.0, 1.0, 20.0);
    BsDate b;
    b.month = r + 1;
    b.day = dayNum - civilDay(sk, tz) + 1;
    b.monthLength = civilDay(skNext, tz) - civilDay(sk, tz);
    b.sankrantiJd = sk;
    double mesha = (r == 0) ? sk : prevCrossing(sun, 0.0, sk - r * 30.44 + 12.0, 1.0, 30.0);
    int gy, gm, gd;
    dayNumberToDate(civilDay(mesha, tz), gy, gm, gd);
    b.year = gy + 57;
    return b;
}

int bsToDay(int y, int m, int d, double tz, const Settings& s, int* monthLen) {
    if (m < 1 || m > 12 || d < 1 || d > 32) return -1;
    auto sun = sunFn(s);
    double mesha = nextCrossing(sun, 0.0, julday(y - 57, 3, 25, 0.0), 1.0, 40.0);
    double sk = (m == 1) ? mesha : nextCrossing(sun, (m - 1) * 30.0, mesha + (m - 1) * 30.44 - 12.0, 1.0, 25.0);
    double skNext = nextCrossing(sun, (m % 12) * 30.0, sk + 20.0, 1.0, 20.0);
    int start = civilDay(sk, tz);
    int len = civilDay(skNext, tz) - start;
    if (monthLen) *monthLen = len;
    if (d > len) return -1;
    return start + d - 1;
}

// ------------------------------------------------------------ Chandramana
LunarInfo lunarAt(double jdUt, double tz, const Settings& s) {
    LunarInfo L;
    auto el = elongFn(s);
    double e = elongation(jdUt, s);
    L.tithi = static_cast<int>(std::floor(e / 12.0)) + 1;
    L.paksha = L.tithi <= 15 ? 0 : 1;
    L.newMoonStart = prevCrossing(el, 0.0, jdUt, 0.5, 32.0);
    L.newMoonEnd = nextCrossing(el, 0.0, jdUt, 0.5, 32.0);
    int r0 = static_cast<int>(std::floor(sunLon(L.newMoonStart, s) / 30.0)) % 12;
    int r1 = static_cast<int>(std::floor(sunLon(L.newMoonEnd, s) / 30.0)) % 12;
    int passed = (r1 - r0 + 12) % 12;
    L.adhika = (passed == 0);
    L.kshaya = (passed >= 2);
    // A lunation that begins with the Sun in Meena is Chaitra, in Mesha is Vaishakha, etc.
    L.amanta = (r0 + 1) % 12 + 1;
    L.purnimanta = (L.paksha == 0) ? L.amanta : (L.amanta % 12 + 1);

    int gy, gm, gd;
    dayNumberToDate(civilDay(jdUt, tz), gy, gm, gd);
    // Nepal Sambat begins on Kartika Shukla Pratipada (Kachhala Thwa 1, epoch 879 CE).
    L.nsMonth = (L.amanta - 8 + 12) % 12 + 1;
    L.nsYear = (L.amanta >= 8 && gm >= 9) ? gy - 879 : gy - 880;
    // Shaka year begins on Chaitra Shukla Pratipada.
    L.shakaYear = (L.amanta >= 10 && gm <= 4) ? gy - 79 : gy - 78;
    L.vsLunarYear = L.shakaYear + 135;
    L.kaliYear = L.shakaYear + 3179;
    L.samvatsara = (L.shakaYear + 11) % 60;  // 0 = Prabhava (Chandramana 60-year cycle)
    return L;
}

// ------------------------------------------------------------- Panchanga
Panchanga panchangaForDay(int dayNum, const Place& p, const Settings& s, bool full) {
    Panchanga P;
    P.dayNum = dayNum;
    dayNumberToDate(dayNum, P.gy, P.gm, P.gd);
    P.vaara = weekday(dayNum);

    double midnight = toUtMidnight(dayNum, p.tz);
    P.sunrise = riseSet(0, midnight, p, true);
    if (P.sunrise == 0 || P.sunrise > midnight + 1.0) P.sunrise = midnight + 0.25;  // polar fallback
    P.sunset = riseSet(0, P.sunrise, p, false);
    if (P.sunset == 0) P.sunset = P.sunrise + 0.5;
    P.nextSunrise = riseSet(0, P.sunrise + 0.5, p, true);
    if (P.nextSunrise == 0) P.nextSunrise = P.sunrise + 1.0;
    P.solarNoon = 0.5 * (P.sunrise + P.sunset);

    P.bs = bsFromDay(dayNum, p.tz, s);
    P.lunar = lunarAt(P.sunrise, p.tz, s);
    P.nsSolarMonth = (P.bs.month - 7 + 12) % 12 + 1;
    P.nsSolarDay = P.bs.day;
    P.nsSolarYear = P.bs.month >= 7 ? P.bs.year - 936 : P.bs.year - 937;

    P.sunLon = sunLon(P.sunrise, s);
    P.moonLon = moonLon(P.sunrise, s);
    P.ayanamsa = ayanamsa(P.sunrise, s);
    double e = norm360(P.moonLon - P.sunLon);
    P.moonIllum = 50.0 * (1.0 - std::cos(e * M_PI / 180.0));
    P.sunRashi = static_cast<int>(P.sunLon / 30.0) % 12;
    P.moonRashi = static_cast<int>(P.moonLon / 30.0) % 12;
    P.ritu = ((P.sunRashi + 1) % 12) / 2;
    P.ayana = (P.sunRashi >= 9 || P.sunRashi <= 2) ? 0 : 1;  // 0 Uttarayana (Makara..Mithuna)

    auto el = elongFn(s);
    P.tithi.index = static_cast<int>(e / 12.0) % 30;
    P.tithi.start = prevCrossing(el, P.tithi.index * 12.0, P.sunrise, 0.05, 2.0);
    P.tithi.end = nextCrossing(el, ((P.tithi.index + 1) % 30) * 12.0, P.sunrise, 0.05, 2.0);
    P.nextTithiIndex = (P.tithi.index + 1) % 30;
    P.nextTithiEnd = nextCrossing(el, ((P.tithi.index + 2) % 30) * 12.0, P.tithi.end + 0.01, 0.05, 2.0);
    P.kshayaTithi = P.nextTithiEnd > 0 && P.nextTithiEnd < P.nextSunrise;
    int tNext = static_cast<int>(elongation(P.nextSunrise, s) / 12.0) % 30;
    P.vriddhiTithi = (tNext == P.tithi.index);

    if (full) {
        auto mo = moonFn(s);
        P.nakshatra.index = static_cast<int>(P.moonLon / NAK) % 27;
        P.nakshatra.start = prevCrossing(mo, P.nakshatra.index * NAK, P.sunrise, 0.05, 2.0);
        P.nakshatra.end = nextCrossing(mo, ((P.nakshatra.index + 1) % 27) * NAK, P.sunrise, 0.05, 2.0);
        auto yo = yogaFn(s);
        double ys = norm360(P.sunLon + P.moonLon);
        P.yoga.index = static_cast<int>(ys / NAK) % 27;
        P.yoga.start = prevCrossing(yo, P.yoga.index * NAK, P.sunrise, 0.05, 2.0);
        P.yoga.end = nextCrossing(yo, ((P.yoga.index + 1) % 27) * NAK, P.sunrise, 0.05, 2.0);
        P.karana.index = static_cast<int>(e / 6.0) % 60;
        P.karana.start = prevCrossing(el, P.karana.index * 6.0, P.sunrise, 0.05, 1.0);
        P.karana.end = nextCrossing(el, ((P.karana.index + 1) % 60) * 6.0, P.sunrise, 0.05, 1.0);

        double mr = riseSet(1, midnight, p, true);
        P.moonrise = (mr > 0 && mr < midnight + 1.0) ? mr : 0.0;
        double ms = riseSet(1, midnight, p, false);
        P.moonset = (ms > 0 && ms < midnight + 1.0) ? ms : 0.0;

        // Rahu Kalam, Yamaganda, Gulika: 1/8 divisions of daytime by weekday.
        static constexpr int RAHU[7] = {7, 1, 6, 4, 5, 3, 2};
        static constexpr int YAMA[7] = {4, 3, 2, 1, 0, 6, 5};
        static constexpr int GULI[7] = {6, 5, 4, 3, 2, 1, 0};
        double seg = (P.sunset - P.sunrise) / 8.0;
        P.rahuStart = P.sunrise + RAHU[P.vaara] * seg;  P.rahuEnd = P.rahuStart + seg;
        P.yamaStart = P.sunrise + YAMA[P.vaara] * seg;  P.yamaEnd = P.yamaStart + seg;
        P.gulikaStart = P.sunrise + GULI[P.vaara] * seg; P.gulikaEnd = P.gulikaStart + seg;
        // Abhijit: 8th of 15 day-muhurtas. Brahma: 14th of 15 night-muhurtas.
        double dayMuhurta = (P.sunset - P.sunrise) / 15.0;
        P.abhijitStart = P.sunrise + 7 * dayMuhurta; P.abhijitEnd = P.abhijitStart + dayMuhurta;
        double prevSunset = riseSet(0, P.sunrise - 1.0, p, false);
        double nightMuhurta = (prevSunset > 0 ? (P.sunrise - prevSunset) : 0.5) / 15.0;
        P.brahmaStart = P.sunrise - 2 * nightMuhurta; P.brahmaEnd = P.sunrise - nightMuhurta;

        // Festivals by Udaya-tithi; a Kshaya tithi is observed on the day it begins,
        // a Vriddhi (repeated) tithi only on its first day.
        int tithi = P.tithi.index + 1;
        double prevSunrise = riseSet(0, P.sunrise - 1.05, p, true);
        int tPrev = prevSunrise > 0 ? static_cast<int>(elongation(prevSunrise, s) / 12.0) % 30 + 1 : -1;
        if (tPrev != tithi) addLunarFestivals(P.festivals, P.lunar.amanta, P.lunar.adhika, tithi);
        if (P.kshayaTithi) {
            int t2 = tithi % 30 + 1;
            int am2 = (tithi == 30) ? (P.lunar.amanta % 12 + 1) : P.lunar.amanta;
            addLunarFestivals(P.festivals, am2, P.lunar.adhika && tithi != 30, t2);
        }
        if (P.bs.day == 1 && P.bs.month == 1) P.festivals.push_back(F_NEW_YEAR);
        if (P.bs.day == 1 && P.bs.month == 10) P.festivals.push_back(F_MAGHE_SANKRANTI);
        if (P.bs.day == 1 && P.bs.month == 4) P.festivals.push_back(F_SHRAWAN_SANKRANTI);
    }
    return P;
}

// --------------------------------------------------------------- Eclipses
std::vector<EclipseInfo> localEclipses(double jdStart, const Place& p, int count) {
    std::vector<EclipseInfo> out;
    double geo[3] = {p.lon, p.lat, p.elev};
    char err[AS_MAXCH];
    double tS = jdStart, tL = jdStart;
    EclipseInfo nextSolar, nextLunar;
    bool haveS = false, haveL = false;
    while (static_cast<int>(out.size()) < count) {
        if (!haveS) {
            double tret[10] = {0}, attr[20] = {0};
            int f = swe_sol_eclipse_when_loc(tS, SEFLG_MOSEPH, geo, tret, attr, 0, err);
            if (f <= 0) break;
            nextSolar = EclipseInfo{};
            nextSolar.solar = true;
            nextSolar.kind = (f & SE_ECL_TOTAL) ? 2 : (f & SE_ECL_ANNULAR) ? 1 : 0;
            nextSolar.maxJd = tret[0]; nextSolar.beginJd = tret[1]; nextSolar.endJd = tret[4];
            nextSolar.totalBegin = tret[2]; nextSolar.totalEnd = tret[3];
            nextSolar.magnitude = attr[0];
            nextSolar.sutakStart = tret[1] - 0.5;  // 4 prahara (12 h) before Sparsha
            tS = tret[0] + 1.0;
            haveS = true;
        }
        if (!haveL) {
            double tret[10] = {0}, attr[20] = {0};
            int f = swe_lun_eclipse_when_loc(tL, SEFLG_MOSEPH, geo, tret, attr, 0, err);
            if (f <= 0) break;
            nextLunar = EclipseInfo{};
            nextLunar.solar = false;
            nextLunar.kind = (f & SE_ECL_TOTAL) ? 2 : (f & SE_ECL_PARTIAL) ? 0 : 3;
            nextLunar.maxJd = tret[0];
            bool umbral = nextLunar.kind != 3;
            nextLunar.beginJd = umbral ? tret[2] : tret[6];
            nextLunar.endJd = umbral ? tret[3] : tret[7];
            nextLunar.totalBegin = tret[4]; nextLunar.totalEnd = tret[5];
            nextLunar.magnitude = umbral ? attr[0] : attr[1];
            nextLunar.sutakStart = umbral ? tret[2] - 0.375 : 0.0;  // 3 prahara (9 h)
            tL = tret[0] + 1.0;
            haveL = true;
        }
        if (nextSolar.maxJd <= nextLunar.maxJd) { out.push_back(nextSolar); haveS = false; }
        else { out.push_back(nextLunar); haveL = false; }
    }
    return out;
}

double nextGlobalLunarEclipse(double jdStart, int* type) {
    double tret[10] = {0};
    char err[AS_MAXCH];
    int f = swe_lun_eclipse_when(jdStart, SEFLG_MOSEPH, 0, tret, 0, err);
    if (type) *type = (f & SE_ECL_TOTAL) ? 2 : (f & SE_ECL_PARTIAL) ? 0 : 3;
    return f > 0 ? tret[0] : 0.0;
}

double nextGlobalSolarEclipse(double jdStart, int* type) {
    double tret[10] = {0};
    char err[AS_MAXCH];
    int f = swe_sol_eclipse_when_glob(jdStart, SEFLG_MOSEPH, 0, tret, 0, err);
    if (type) *type = (f & SE_ECL_TOTAL) ? 2 : (f & SE_ECL_ANNULAR) ? 1 : (f & SE_ECL_ANNULAR_TOTAL) ? 4 : 0;
    return f > 0 ? tret[0] : 0.0;
}

} // namespace mk
