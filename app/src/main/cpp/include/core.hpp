// Surya-Chandra Mahakosh — native astronomical & Jyotisha core (C++20).
//
// Engine A (Drik Ganita) is the Swiss Ephemeris (Astrodienst, AGPL-3.0) in its
// built-in Moshier analytical mode, so no ephemeris data files are required.
// Engine B is a classical Surya Siddhanta model implemented here from the
// canonical constants (Burgess translation, 1860).
//
// All angles are degrees, all instants are Julian Day numbers in UT unless a
// name says otherwise. A "civil day number" is the integer JD of local noon,
// i.e. floor(jd_ut + tz/24 + 0.5).
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace mk {

enum class Engine : int { Drik = 0, SuryaSiddhanta = 1 };

struct Settings {
    Engine engine = Engine::Drik;
    int ayanamsa = 0;      // 0 Lahiri, 1 True Citra, 2 KP, 3 Raman, 4 Yukteswar, 5 Fagan-Bradley
    bool trueNode = false; // false = mean Rahu (traditional), true = true node
};

struct Place {
    double lat = 27.7172;
    double lon = 85.3240;
    double elev = 1350.0;
    double tz = 5.75;      // offset in hours valid for the date being computed
};

enum : int { SUN = 0, MOON, MARS, MERCURY, JUPITER, VENUS, SATURN, RAHU, KETU };

// ---------------------------------------------------------------- astro.cpp
double norm360(double x);
double wrap180(double x);
double julday(int y, int m, int d, double hourUt);
void revjul(double jd, int& y, int& m, int& d, double& hour);
int civilDay(double jdUt, double tz);
int dayNumber(int y, int m, int d);            // civil day number of a Gregorian date
void dayNumberToDate(int n, int& y, int& m, int& d);
int weekday(int dayNum);                       // 0 = Sunday

double ayanamsa(double jdUt, const Settings& s);

struct Body { double lon = 0, lat = 0, speed = 0; };
Body body(int planet, double jdUt, const Settings& s);   // sidereal
double sunLon(double jdUt, const Settings& s);
double moonLon(double jdUt, const Settings& s);
double elongation(double jdUt, const Settings& s);       // moon - sun, 0..360

double ascendant(double jdUt, const Place& p, const Settings& s);  // sidereal
void houseCusps(double jdUt, const Place& p, const Settings& s, char hsys,
                std::array<double, 12>& cusps, double& asc, double& mc);

// Rise/set of Sun (0) or Moon (1) after jdStart, upper limb + standard refraction.
// Returns 0 when the body does not rise/set (polar day/night).
double riseSet(int which, double jdStart, const Place& p, bool rise);

using AngleFn = std::function<double(double)>;
// First instant after t0 (within span days) where fn(t) passes `target` increasing.
double nextCrossing(const AngleFn& fn, double target, double t0, double step, double span);
// Last instant before t0 (within span days) where fn(t) passed `target` increasing.
double prevCrossing(const AngleFn& fn, double target, double t0, double step, double span);

// ------------------------------------------------------------- calendar.cpp
struct BsDate {
    int year = 0, month = 0, day = 0, monthLength = 0;
    double sankrantiJd = 0;  // UT instant of the Sankranti that opened the month
};
// Bikram Sambat computed astronomically: a solar month starts on the civil day
// that contains the sidereal Sankranti (Nepal Standard Time civil day).
BsDate bsFromDay(int dayNum, double tz, const Settings& s);
int bsToDay(int y, int m, int d, double tz, const Settings& s, int* monthLen = nullptr); // -1 if invalid

struct LunarInfo {
    int tithi = 1;            // 1..30 (15 Purnima, 30 Amavasya)
    int paksha = 0;           // 0 Shukla / Thwa, 1 Krishna / Ga
    int amanta = 1;           // 1 Chaitra .. 12 Phalguna
    int purnimanta = 1;
    bool adhika = false;      // no Sankranti inside the lunation
    bool kshaya = false;      // two Sankrantis inside the lunation
    double newMoonStart = 0, newMoonEnd = 0;
    int nsYear = 0, nsMonth = 1; // Nepal Sambat (lunar, Kachhala = 1)
    int shakaYear = 0, vsLunarYear = 0, kaliYear = 0, samvatsara = 0;
};
LunarInfo lunarAt(double jdUt, double tz, const Settings& s);

struct Anga { int index = 0; double start = 0, end = 0; };

struct Panchanga {
    int dayNum = 0, gy = 0, gm = 0, gd = 0, vaara = 0;
    BsDate bs;
    LunarInfo lunar;
    int nsSolarYear = 0, nsSolarMonth = 0, nsSolarDay = 0;
    double sunrise = 0, sunset = 0, nextSunrise = 0, moonrise = 0, moonset = 0, solarNoon = 0;
    Anga tithi, nakshatra, yoga, karana;
    bool kshayaTithi = false, vriddhiTithi = false;
    int nextTithiIndex = 0; double nextTithiEnd = 0;
    double sunLon = 0, moonLon = 0, ayanamsa = 0, moonIllum = 0;
    int sunRashi = 0, moonRashi = 0, ritu = 0, ayana = 0;
    double rahuStart = 0, rahuEnd = 0, yamaStart = 0, yamaEnd = 0, gulikaStart = 0, gulikaEnd = 0;
    double abhijitStart = 0, abhijitEnd = 0, brahmaStart = 0, brahmaEnd = 0;
    std::vector<int> festivals;
};
Panchanga panchangaForDay(int dayNum, const Place& p, const Settings& s, bool full = true);

struct EclipseInfo {
    bool solar = true;
    int kind = 0;            // 0 partial, 1 annular, 2 total, 3 penumbral, 4 annular-total
    double maxJd = 0, beginJd = 0, endJd = 0, totalBegin = 0, totalEnd = 0;
    double magnitude = 0, sutakStart = 0;
};
std::vector<EclipseInfo> localEclipses(double jdStart, const Place& p, int count);
double nextGlobalLunarEclipse(double jdStart, int* type);
double nextGlobalSolarEclipse(double jdStart, int* type);

// ------------------------------------------------------------- jyotish.cpp
struct PlanetInfo {
    double lon = 0, speed = 0;
    int rashi = 0, nak = 0, pada = 1, house = 1, bhava = 1;
    double deg = 0;
    bool retro = false, combust = false;
    int dignity = 0;         // 0 n/a, 1 exalted, 2 moolatrikona, 3 own, 4 friend, 5 neutral, 6 enemy, 7 debilitated
};

struct DashaPeriod { int lord = 0; double start = 0, end = 0; std::vector<DashaPeriod> sub; };

struct Kundali {
    double jdUt = 0, ayanamsa = 0, asc = 0, mc = 0;
    std::array<double, 12> cusps{};
    std::array<PlanetInfo, 10> pl{};                 // 0..8 grahas, 9 = Lagna
    std::array<std::array<int, 10>, 16> varga{};     // 16 Shodashvarga x (9 grahas + Lagna)
    std::array<std::array<int, 12>, 7> bav{};        // Bhinnashtakavarga, indexed by rashi
    std::array<int, 12> sav{};
    std::vector<DashaPeriod> vimshottari, yogini;
    // Cheena attributes
    int nwaran = 0, gana = 0, nadi = 0, yoni = 0, varna = 0, vashya = 0, tatwa = 0, paya = 0;
    double sunrise = 0, ishtaGhati = 0; int vaara = 0;
    int tithi = 1, yoga = 0, karana = 0;
    BsDate bs; LunarInfo lunar;
    int ayana = 0, ritu = 0;
    std::vector<int> yogas;      // detected yoga codes
    bool manglik = false; int manglikFrom = 0; bool manglikCancelled = false;
};
Kundali computeKundali(double jdUt, const Place& p, const Settings& s, char hsys);
int vargaRashi(int vargaIdx, double lon);
std::vector<DashaPeriod> subPeriods(const DashaPeriod& parent, bool yogini);

struct Milan {
    double varna = 0, vashya = 0, tara = 0, yoni = 0, maitri = 0, gana = 0, bhakoot = 0, nadi = 0, total = 0;
    bool nadiDosha = false, nadiParihara = false, bhakootDosha = false, bhakootParihara = false;
    bool boyManglik = false, girlManglik = false, manglikBalanced = false;
};
Milan ashtakoota(const Kundali& boy, const Kundali& girl);

struct TransitInfo {
    std::array<PlanetInfo, 9> now{};
    std::array<int, 9> fromMoon{}, fromLagna{}, bindus{};
    int sadeSati = 0;   // 0 none, 1 rising (12th), 2 peak (1st), 3 setting (2nd)
    int dhaiya = 0;     // 0 none, 4 or 8 (house of Saturn from Moon)
};
TransitInfo transits(const Kundali& natal, double jdUt, const Settings& s);

double solarReturn(double natalJd, int age, const Settings& s);
double tithiPravesha(double natalJd, int age, const Settings& s);
int horaLord(double jdUt, const Place& p, const Settings& s);

struct InverseHit { double jdUt = 0; int matched = 0; };
std::vector<InverseHit> inverseSearch(const std::array<int, 10>& rashis, int y0, int y1,
                                      const Place& p, const Settings& s, int maxHits);

// ------------------------------------------------------------ imageproc.cpp
struct ChartDetect {
    bool found = false; int type = 0;   // 1 North-Indian diamond, 2 South-Indian square
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0; double confidence = 0;
};
// In-place: grayscale -> illumination-normalised Sauvola binarisation; returns chart box.
ChartDetect processCheenaImage(std::vector<uint8_t>& gray, int w, int h);

// -------------------------------------------------------------------- kdf
// Argon2id (RFC 9106, PHC reference implementation). Returns false on error.
bool argon2id(const uint8_t* pwd, size_t pwdLen, const uint8_t* salt, size_t saltLen,
              uint32_t tCost, uint32_t mKiB, uint32_t lanes, uint8_t* out, size_t outLen);
void secureZero(void* p, size_t n);

} // namespace mk
