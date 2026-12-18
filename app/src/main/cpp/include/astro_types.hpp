#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mahakosh {

enum class EphemerisMode : int32_t {
    DRIK_GANITA = 0,     // Modern astronomical (VSOP87 / ELP2000-82B + IAU2000B)
    SURYA_SIDDHANTA = 1  // Classical Surya Siddhanta (Kali Ahargana + Manda/Shighra)
};

enum class AyanamsaType : int32_t {
    LAHIRI = 0,          // Chitrapaksha (Default, Nepal Panchanga Nirnayak Bikas Samiti)
    TRUE_CITRA = 1,
    KP = 2,              // Krishnamurti
    RAMAN = 3,
    YUKTESWAR = 4,
    FAGAN_BRADLEY = 5
};

enum class HouseSystem : int32_t {
    WHOLE_SIGN = 0,      // Rashi Chakra
    SRIPATI = 1,         // Bhava Chalit (Porphyry)
    EQUAL = 2,
    PLACIDUS = 3         // KP
};

enum class PlanetId : int32_t {
    SUN = 0,
    MOON = 1,
    MARS = 2,
    MERCURY = 3,
    JUPITER = 4,
    VENUS = 5,
    SATURN = 6,
    RAHU = 7,
    KETU = 8,
    LAGNA = 9
};

struct ObserverLocation {
    double latitude_deg = 27.7172;    // Kathmandu
    double longitude_deg = 85.3240;
    double elevation_m = 1350.0;
    double tz_offset_hours = 5.75;    // UTC+5:45
};

struct PlanetPosition {
    PlanetId id = PlanetId::SUN;
    double tropical_lon = 0.0;
    double sidereal_lon = 0.0;
    double latitude = 0.0;
    double distance_au = 1.0;
    double speed_deg_per_day = 0.0;
    int32_t rashi = 0;                // 0..11 (Mesha..Meena)
    double deg_in_rashi = 0.0;        // 0..30
    int32_t nakshatra = 0;            // 0..26
    int32_t pada = 1;                 // 1..4
    bool retrograde = false;
    bool combust = false;
    int32_t dignity_code = 0;         // 0=Neutral, 1=Exalted, 2=Moolatrikona, 3=Own, 4=Friend, 5=Enemy, 6=Debilitated
};

struct BsDate {
    int32_t year = 2083;
    int32_t month = 1;                // 1..12 (Baisakh..Chaitra)
    int32_t day = 1;
    int32_t days_in_month = 30;
    bool from_table = false;          // True if verified against NPBS table (1900-2100 BS)
};

struct NepalSambatDate {
    int32_t year = 1147;
    int32_t month = 1;                // 1..12 (Kachhala..Kaula)
    int32_t paksha = 0;               // 0=Thwa (Shukla), 1=Ga (Krishna)
    int32_t tithi = 1;                // 1..15
    bool is_anala = false;            // Intercalary (Adhika) month
    bool is_nhanla = false;           // Reduced (Kshaya) month
};

struct ShakaDate {
    int32_t year = 1948;
    int32_t purnimanta_month = 1;     // 1..12 (Chaitra..Phalguna)
    int32_t amanta_month = 1;         // 1..12
    int32_t paksha = 0;               // 0=Shukla, 1=Krishna
    int32_t tithi = 1;                // 1..15
    bool is_adhika_masa = false;
    bool is_kshaya_masa = false;
};

struct PanchangaAnga {
    int32_t index = 0;
    double start_jd_ut = 0.0;
    double end_jd_ut = 0.0;
    double fraction_elapsed = 0.0;
};

struct DailyPanchanga {
    double jd_ut = 0.0;
    int32_t greg_year = 2026;
    int32_t greg_month = 1;
    int32_t greg_day = 1;
    int32_t vaara = 0;                // 0=Sunday..6=Saturday
    int32_t kali_yuga_year = 5127;

    BsDate bs;
    NepalSambatDate ns_lunar;
    int32_t ns_solar_year = 1147;
    int32_t ns_solar_month = 1;
    int32_t ns_solar_day = 1;
    ShakaDate shaka;

    double sunrise_jd_ut = 0.0;
    double sunset_jd_ut = 0.0;
    double moonrise_jd_ut = 0.0;
    double moonset_jd_ut = 0.0;
    double solar_noon_jd_ut = 0.0;
    double dinamana_hours = 12.0;
    double ratrimana_hours = 12.0;

    PanchangaAnga tithi;
    PanchangaAnga next_tithi;
    bool is_kshaya_tithi = false;
    bool is_vriddhi_tithi = false;

    PanchangaAnga nakshatra;
    PanchangaAnga yoga;
    PanchangaAnga karana;

    double sun_sidereal_lon = 0.0;
    double moon_sidereal_lon = 0.0;
    double moon_illumination_pct = 0.0;
    double ayanamsa_deg = 0.0;
    int32_t ritu = 0;                 // 0..5 (Vasanta..Shishira)
    int32_t ayana = 0;                // 0=Uttarayana, 1=Dakshinayana

    // Dinamana Muhurtas (start/end JD UT)
    double rahu_kalam_start = 0.0, rahu_kalam_end = 0.0;
    double yamaganda_start = 0.0, yamaganda_end = 0.0;
    double gulika_start = 0.0, gulika_end = 0.0;
    double abhijit_start = 0.0, abhijit_end = 0.0;
    double brahma_start = 0.0, brahma_end = 0.0;
};

struct EclipseEvent {
    bool is_solar = true;
    int32_t type = 0;                 // 0=Partial, 1=Annular, 2=Total, 3=Penumbral
    double peak_jd_ut = 0.0;
    double sparsha_jd_ut = 0.0;
    double moksha_jd_ut = 0.0;
    double magnitude = 0.0;
    double sutak_start_jd_ut = 0.0;
};

struct KundaliChart {
    double jd_ut = 0.0;
    double ayanamsa_deg = 0.0;
    double ishtakala_ghati = 0.0;
    int32_t ghati = 0;
    int32_t pala = 0;
    int32_t vipala = 0;
    double lagna_sidereal = 0.0;
    std::array<double, 12> house_cusps{};
    std::array<PlanetPosition, 10> planets{}; // 0..8 Grahas + 9 Lagna
    std::array<std::array<int32_t, 9>, 16> varga_rashis{}; // 16 Shodashvargas x 9 planets
    std::array<int32_t, 16> varga_lagna_rashis{};
    std::string nwaran_syllable;
    int32_t gana = 0;     // 0=Deva, 1=Manushya, 2=Rakshasa
    int32_t nadi = 0;     // 0=Adi, 1=Madhya, 2=Antya
    int32_t yoni = 0;     // 0..13
    int32_t varna = 0;    // 0..3
    int32_t vashya = 0;   // 0..4
};

struct ShadbalaResult {
    std::array<double, 7> sthana_bala{};
    std::array<double, 7> dig_bala{};
    std::array<double, 7> kala_bala{};
    std::array<double, 7> chesta_bala{};
    std::array<double, 7> naisargika_bala{};
    std::array<double, 7> drik_bala{};
    std::array<double, 7> total_virupas{};
    std::array<double, 7> total_rupas{};
    std::array<std::array<int32_t, 12>, 7> bhinnashtakavarga{};
    std::array<int32_t, 12> sarvashtakavarga{};
    std::array<int32_t, 8> charakarakas{}; // AK..DK planet IDs
};

struct DashaPeriod {
    int32_t planet_or_lord = 0;
    double start_jd_ut = 0.0;
    double end_jd_ut = 0.0;
    int32_t level = 0; // 0=Maha, 1=Antar, 2=Pratyantar, 3=Sookshma, 4=Prana
};

struct AshtakootaResult {
    double varna = 0.0;       // max 1
    double vashya = 0.0;      // max 2
    double tara = 0.0;        // max 3
    double yoni = 0.0;        // max 4
    double graha_maitri = 0.0;// max 5
    double gana = 0.0;        // max 6
    double bhakoot = 0.0;     // max 7
    double nadi = 0.0;        // max 8
    double total = 0.0;       // max 36
    bool nadi_parihara = false;
    bool bhakoot_parihara = false;
    bool gana_parihara = false;
    bool manglik_boy = false;
    bool manglik_girl = false;
    bool manglik_cancelled = false;
};

struct VastuMagneticResult {
    double declination_deg = 0.0;
    double inclination_deg = 0.0;
    double total_intensity_nt = 0.0;
    double true_bearing_deg = 0.0;
    std::string vastu_zone;
};

struct CheenaScanResult {
    bool grid_detected = false;
    int32_t extracted_lagna_rashi = 1;
    std::array<std::vector<int32_t>, 12> house_planets{}; // 1..12 houses
    int32_t detected_bs_year = 0;
    int32_t detected_bs_month = 0;
    int32_t detected_bs_day = 0;
    double confidence = 0.0;
    std::string audit_notes;
};

} // namespace mahakosh
