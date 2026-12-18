#include "kundali_varga.hpp"
#include "ephemeris_engine.hpp"
#include "panchanga_eclipses.hpp"
#include <cmath>

namespace mahakosh {

namespace {
// 108 Nakshatra-Pada Nwaran syllables (Nepali/Vedic standard)
static constexpr const char* NWARAN_108[108] = {
    "Chu","Che","Cho","La", "Li","Lu","Le","Lo", "A","I","U","E",
    "O","Va","Vi","Vu", "Ve","Vo","Ka","Ki", "Ku","Gha","Nga","Chha",
    "Ke","Ko","Ha","Hi", "Hu","He","Ho","Da", "Di","Du","De","Do",
    "Ma","Mi","Mu","Me", "Mo","Ta","Ti","Tu", "Te","To","Pa","Pi",
    "Pu","Sha","Na","Tha", "Pe","Po","Ra","Ri", "Ru","Re","Ro","Ta",
    "Ti","Tu","Te","To", "Na","Ni","Nu","Ne", "No","Ya","Yi","Yu",
    "Ye","Yo","Bha","Bhi", "Bhu","Dha","Pha","Dha", "Bhe","Bho","Ja","Ji",
    "Ju","Je","Jo","Kha", "Ga","Gi","Gu","Ge", "Go","Sa","Si","Su",
    "Se","So","Da","Di", "Du","Tha","Jha","Nya", "De","Do","Cha","Chi"
};

static constexpr int8_t NAK_GANA[27] = {
    0,1,2,1,0,1,0,0,2, 2,1,1,0,2,0,2,0,2, 2,1,1,0,2,2,1,1,0
};
static constexpr int8_t NAK_NADI[27] = {
    0,1,2,2,1,0,0,1,2, 2,1,0,0,1,2,2,1,0, 0,1,2,2,1,0,0,1,2
};
static constexpr int8_t NAK_YONI[27] = {
    0,1,2,3,3,4,5,2,5, 6,6,7,8,9,8,9,10,10, 4,11,12,11,13,0,13,7,1
};

// Exaltation & Debilitation rashis (0..11) for Sun..Saturn
static constexpr int8_t EXALT_RASHI[7] = {0, 1, 9, 5, 3, 11, 6};
static constexpr int8_t DEBIL_RASHI[7] = {6, 7, 3, 11, 9, 5, 0};
static constexpr int8_t OWN_RASHI_1[7] = {4, 3, 0, 2, 8, 1, 9};
static constexpr int8_t OWN_RASHI_2[7] = {4, 3, 7, 5, 11, 6, 10};

} // namespace

int32_t compute_varga_rashi(int32_t varga_idx, double sidereal_lon) {
    double lon = normalize_deg(sidereal_lon);
    int32_t r = static_cast<int32_t>(std::floor(lon / 30.0)) % 12;
    double deg = std::fmod(lon, 30.0);
    bool odd = (r % 2 == 0); // Mesha=0 is odd sign (1)

    switch (varga_idx) {
        case 0: return r; // D1 Rashi
        case 1: { // D2 Hora
            int half = (deg < 15.0) ? 0 : 1;
            return odd ? (half == 0 ? 4 : 3) : (half == 0 ? 3 : 4);
        }
        case 2: { // D3 Drekkana
            int part = static_cast<int>(deg / 10.0);
            return (r + part * 4) % 12;
        }
        case 3: { // D4 Chaturthamsha
            int part = static_cast<int>(deg / 7.5);
            return (r + part * 3) % 12;
        }
        case 4: { // D7 Saptamsha
            int part = static_cast<int>(deg / (30.0 / 7.0));
            return ((odd ? r : (r + 6)) + part) % 12;
        }
        case 5: { // D9 Navamsha
            int part = static_cast<int>(deg / (30.0 / 9.0));
            int start = (r % 4) * 3; // Movable->Mesha, Fixed->Makara, Dual->Tula... wait: Fire(0,4,8)->0, Earth(1,5,9)->9, Air(2,6,10)->6, Water(3,7,11)->3
            int elem = r % 4;
            int elem_start[4] = {0, 9, 6, 3};
            (void)start;
            return (elem_start[elem] + part) % 12;
        }
        case 6: { // D10 Dashamsha
            int part = static_cast<int>(deg / 3.0);
            return ((odd ? r : (r + 8)) + part) % 12;
        }
        case 7: { // D12 Dwadashamsha
            int part = static_cast<int>(deg / 2.5);
            return (r + part) % 12;
        }
        case 8: { // D16 Shodashamsha
            int part = static_cast<int>(deg / (30.0 / 16.0));
            int mod3 = r % 3;
            int start = (mod3 == 0) ? 0 : (mod3 == 1 ? 4 : 8);
            return (start + part) % 12;
        }
        case 9: { // D20 Vimshamsha
            int part = static_cast<int>(deg / 1.5);
            int mod3 = r % 3;
            int start = (mod3 == 0) ? 0 : (mod3 == 1 ? 8 : 4);
            return (start + part) % 12;
        }
        case 10: { // D24 Chaturvimshamsha
            int part = static_cast<int>(deg / 1.25);
            return ((odd ? 4 : 3) + part) % 12;
        }
        case 11: { // D27 Saptavimshamsha
            int part = static_cast<int>(deg / (30.0 / 27.0));
            int elem = r % 4;
            int elem_start[4] = {0, 3, 6, 9};
            return (elem_start[elem] + part) % 12;
        }
        case 12: { // D30 Trimshamsha
            if (odd) {
                if (deg < 5.0) return 0;
                if (deg < 10.0) return 10;
                if (deg < 18.0) return 8;
                if (deg < 25.0) return 2;
                return 6;
            } else {
                if (deg < 5.0) return 1;
                if (deg < 12.0) return 5;
                if (deg < 20.0) return 11;
                if (deg < 25.0) return 9;
                return 7;
            }
        }
        case 13: { // D40 Khavedamsha
            int part = static_cast<int>(deg / 0.75);
            return ((odd ? 0 : 6) + part) % 12;
        }
        case 14: { // D45 Akshavedamsha
            int part = static_cast<int>(deg / (30.0 / 45.0));
            int mod3 = r % 3;
            int start = (mod3 == 0) ? 0 : (mod3 == 1 ? 4 : 8);
            return (start + part) % 12;
        }
        case 15: { // D60 Shashtiamsha
            int part = static_cast<int>(deg / 0.5);
            return (r + part) % 12;
        }
        default: return r;
    }
}

KundaliChart compute_kundali(
    double jd_ut,
    const ObserverLocation& loc,
    EphemerisMode mode,
    AyanamsaType ayanamsa,
    HouseSystem house_sys
) {
    KundaliChart chart;
    chart.jd_ut = jd_ut;
    chart.ayanamsa_deg = compute_ayanamsa(jd_ut, ayanamsa);
    chart.lagna_sidereal = compute_lagna_sidereal(jd_ut, loc, mode, ayanamsa);
    chart.house_cusps = compute_house_cusps(jd_ut, loc, house_sys, mode, ayanamsa);

    auto grahas = compute_all_grahas(jd_ut, mode, ayanamsa);
    for (int i = 0; i < 9; ++i) {
        chart.planets[i] = grahas[i];
        if (i < 7) {
            if (grahas[i].rashi == EXALT_RASHI[i]) chart.planets[i].dignity_code = 1;
            else if (grahas[i].rashi == DEBIL_RASHI[i]) chart.planets[i].dignity_code = 6;
            else if (grahas[i].rashi == OWN_RASHI_1[i] || grahas[i].rashi == OWN_RASHI_2[i]) chart.planets[i].dignity_code = 3;
        }
    }
    PlanetPosition lagna_pos;
    lagna_pos.id = PlanetId::LAGNA;
    lagna_pos.sidereal_lon = chart.lagna_sidereal;
    lagna_pos.tropical_lon = normalize_deg(chart.lagna_sidereal + chart.ayanamsa_deg);
    lagna_pos.rashi = static_cast<int32_t>(std::floor(chart.lagna_sidereal / 30.0)) % 12;
    lagna_pos.deg_in_rashi = std::fmod(chart.lagna_sidereal, 30.0);
    lagna_pos.nakshatra = static_cast<int32_t>(std::floor(chart.lagna_sidereal / (360.0 / 27.0))) % 27;
    lagna_pos.pada = 1 + static_cast<int32_t>(std::floor(std::fmod(chart.lagna_sidereal, 360.0 / 27.0) / (360.0 / 108.0))) % 4;
    chart.planets[9] = lagna_pos;

    for (int v = 0; v < 16; ++v) {
        for (int p = 0; p < 9; ++p) {
            chart.varga_rashis[v][p] = compute_varga_rashi(v, chart.planets[p].sidereal_lon);
        }
        chart.varga_lagna_rashis[v] = compute_varga_rashi(v, chart.lagna_sidereal);
    }

    // Ishtakala in Ghati-Pala-Vipala anchored to local Sunrise
    int32_t gy, gm, gd;
    double uh;
    jd_to_gregorian(jd_ut + loc.tz_offset_hours / 24.0, gy, gm, gd, uh);
    double jd_mid = gregorian_to_jd(gy, gm, gd, 0.0) - loc.tz_offset_hours / 24.0;
    double sr, ss, sn, mr, ms;
    compute_rise_set(jd_mid, loc, sr, ss, sn, mr, ms);
    if (jd_ut < sr) {
        compute_rise_set(jd_mid - 1.0, loc, sr, ss, sn, mr, ms);
    }
    double days_since_sr = std::max(0.0, jd_ut - sr);
    chart.ishtakala_ghati = days_since_sr * 60.0;
    chart.ghati = static_cast<int32_t>(std::floor(chart.ishtakala_ghati));
    double rem_pala = (chart.ishtakala_ghati - chart.ghati) * 60.0;
    chart.pala = static_cast<int32_t>(std::floor(rem_pala));
    chart.vipala = static_cast<int32_t>(std::floor((rem_pala - chart.pala) * 60.0));

    // Moon Nakshatra-Pada Nwaran & Cheena attributes
    int32_t m_nak = chart.planets[1].nakshatra;
    int32_t m_pada = chart.planets[1].pada;
    int32_t idx108 = (m_nak * 4 + (m_pada - 1)) % 108;
    chart.nwaran_syllable = NWARAN_108[idx108];
    chart.gana = NAK_GANA[m_nak];
    chart.nadi = NAK_NADI[m_nak];
    chart.yoni = NAK_YONI[m_nak];

    int32_t m_rashi = chart.planets[1].rashi;
    // Varna: 0=Brahmin(Water 3,7,11), 1=Kshatriya(Fire 0,4,8), 2=Vaishya(Earth 1,5,9), 3=Shudra(Air 2,6,10)
    static constexpr int8_t RASHI_VARNA[12] = {1,2,3,0, 1,2,3,0, 1,2,3,0};
    static constexpr int8_t RASHI_VASHYA[12] = {0,0,1,3, 2,1,1,4, 0,3,1,3};
    chart.varna = RASHI_VARNA[m_rashi];
    chart.vashya = RASHI_VASHYA[m_rashi];

    return chart;
}

} // namespace mahakosh
