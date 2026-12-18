#include <jni.h>
#include "astro_types.hpp"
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
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

using namespace mahakosh;

namespace {
std::string jstring_to_std(JNIEnv* env, jstring js) {
    if (!js) return {};
    jsize len = env->GetStringUTFLength(js);
    if (len <= 0 || len > 1048576) return {};
    const char* chars = env->GetStringUTFChars(js, nullptr);
    if (!chars) return {};
    std::string out(chars, static_cast<size_t>(len));
    env->ReleaseStringUTFChars(js, chars);
    return out;
}

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"' || c == '\\') out.push_back('\\');
        if (static_cast<unsigned char>(c) >= 0x20) out.push_back(c);
    }
    return out;
}
} // namespace

extern "C" {

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeComputeDailyPanchanga(
    JNIEnv* env, jobject /*thiz*/,
    jint year, jint month, jint day,
    jdouble lat, jdouble lon, jdouble elev, jdouble tzHours,
    jint ephemMode, jint ayanamsaType
) {
    if (year < -3000 || year > 4000 || month < 1 || month > 12 || day < 1 || day > 31) {
        return env->NewStringUTF("{\"error\":\"Invalid date\"}");
    }
    ObserverLocation loc{std::clamp(lat, -89.9, 89.9), std::clamp(lon, -180.0, 180.0), std::clamp(elev, -500.0, 9000.0), std::clamp(tzHours, -12.0, 14.0)};
    auto mode = (ephemMode == 1) ? EphemerisMode::SURYA_SIDDHANTA : EphemerisMode::DRIK_GANITA;
    auto ayan = static_cast<AyanamsaType>(std::clamp(ayanamsaType, 0, 5));

    DailyPanchanga p = compute_daily_panchanga(year, month, day, loc, mode, ayan);

    std::ostringstream os;
    os << "{"
       << "\"jdUt\":" << p.jd_ut << ","
       << "\"vaara\":" << p.vaara << ","
       << "\"kaliYuga\":" << p.kali_yuga_year << ","
       << "\"bsYear\":" << p.bs.year << ",\"bsMonth\":" << p.bs.month << ",\"bsDay\":" << p.bs.day << ",\"bsDaysInMonth\":" << p.bs.days_in_month << ","
       << "\"nsLunarYear\":" << p.ns_lunar.year << ",\"nsLunarMonth\":" << p.ns_lunar.month << ",\"nsLunarPaksha\":" << p.ns_lunar.paksha << ",\"nsLunarTithi\":" << p.ns_lunar.tithi << ",\"nsAnala\":" << (p.ns_lunar.is_anala ? "true" : "false") << ","
       << "\"nsSolarYear\":" << p.ns_solar_year << ",\"nsSolarMonth\":" << p.ns_solar_month << ",\"nsSolarDay\":" << p.ns_solar_day << ","
       << "\"shakaYear\":" << p.shaka.year << ",\"shakaPurnimanta\":" << p.shaka.purnimanta_month << ",\"shakaAmanta\":" << p.shaka.amanta_month << ",\"adhikaMasa\":" << (p.shaka.is_adhika_masa ? "true" : "false") << ","
       << "\"sunriseJd\":" << p.sunrise_jd_ut << ",\"sunsetJd\":" << p.sunset_jd_ut << ",\"moonriseJd\":" << p.moonrise_jd_ut << ",\"moonsetJd\":" << p.moonset_jd_ut << ",\"solarNoonJd\":" << p.solar_noon_jd_ut << ","
       << "\"dinamanaHours\":" << p.dinamana_hours << ",\"ratrimanaHours\":" << p.ratrimana_hours << ","
       << "\"tithiIdx\":" << p.tithi.index << ",\"tithiEndJd\":" << p.tithi.end_jd_ut << ",\"tithiFrac\":" << p.tithi.fraction_elapsed << ",\"kshayaTithi\":" << (p.is_kshaya_tithi ? "true" : "false") << ",\"vriddhiTithi\":" << (p.is_vriddhi_tithi ? "true" : "false") << ","
       << "\"nakshatraIdx\":" << p.nakshatra.index << ",\"nakshatraEndJd\":" << p.nakshatra.end_jd_ut << ","
       << "\"yogaIdx\":" << p.yoga.index << ",\"yogaEndJd\":" << p.yoga.end_jd_ut << ","
       << "\"karanaIdx\":" << p.karana.index << ",\"karanaEndJd\":" << p.karana.end_jd_ut << ","
       << "\"sunLon\":" << p.sun_sidereal_lon << ",\"moonLon\":" << p.moon_sidereal_lon << ",\"moonIllum\":" << p.moon_illumination_pct << ",\"ayanamsa\":" << p.ayanamsa_deg << ","
       << "\"ritu\":" << p.ritu << ",\"ayana\":" << p.ayana << ","
       << "\"rahuStart\":" << p.rahu_kalam_start << ",\"rahuEnd\":" << p.rahu_kalam_end << ","
       << "\"yamaStart\":" << p.yamaganda_start << ",\"yamaEnd\":" << p.yamaganda_end << ","
       << "\"gulikaStart\":" << p.gulika_start << ",\"gulikaEnd\":" << p.gulika_end << ","
       << "\"abhijitStart\":" << p.abhijit_start << ",\"abhijitEnd\":" << p.abhijit_end << ","
       << "\"brahmaStart\":" << p.brahma_start << ",\"brahmaEnd\":" << p.brahma_end
       << "}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeComputeKundali(
    JNIEnv* env, jobject /*thiz*/,
    jint year, jint month, jint day, jdouble localHour,
    jdouble lat, jdouble lon, jdouble elev, jdouble tzHours,
    jint ephemMode, jint ayanamsaType, jint houseSys
) {
    double ut_hour = localHour - tzHours;
    double jd_ut = gregorian_to_jd(year, month, day, ut_hour);
    ObserverLocation loc{std::clamp(lat, -89.9, 89.9), std::clamp(lon, -180.0, 180.0), std::clamp(elev, -500.0, 9000.0), std::clamp(tzHours, -12.0, 14.0)};
    auto mode = (ephemMode == 1) ? EphemerisMode::SURYA_SIDDHANTA : EphemerisMode::DRIK_GANITA;
    auto ayan = static_cast<AyanamsaType>(std::clamp(ayanamsaType, 0, 5));
    auto hsys = static_cast<HouseSystem>(std::clamp(houseSys, 0, 3));

    KundaliChart c = compute_kundali(jd_ut, loc, mode, ayan, hsys);
    ShadbalaResult sb = compute_shadbala_and_ashtakavarga(c);
    auto vim = compute_vimshottari_maha(jd_ut, c.planets[1].sidereal_lon);
    auto yog = compute_yogini_maha(jd_ut, c.planets[1].sidereal_lon);

    std::ostringstream os;
    os << "{"
       << "\"jdUt\":" << c.jd_ut << ",\"ayanamsa\":" << c.ayanamsa_deg << ",\"lagna\":" << c.lagna_sidereal << ","
       << "\"ghati\":" << c.ghati << ",\"pala\":" << c.pala << ",\"vipala\":" << c.vipala << ","
       << "\"nwaran\":\"" << json_escape(c.nwaran_syllable) << "\","
       << "\"gana\":" << c.gana << ",\"nadi\":" << c.nadi << ",\"yoni\":" << c.yoni << ",\"varna\":" << c.varna << ",\"vashya\":" << c.vashya << ","
       << "\"planets\":[";
    for (int i = 0; i < 10; ++i) {
        if (i > 0) os << ",";
        const auto& pl = c.planets[i];
        os << "{\"id\":" << static_cast<int>(pl.id)
           << ",\"lon\":" << pl.sidereal_lon
           << ",\"rashi\":" << pl.rashi
           << ",\"deg\":" << pl.deg_in_rashi
           << ",\"nak\":" << pl.nakshatra
           << ",\"pada\":" << pl.pada
           << ",\"retro\":" << (pl.retrograde ? "true" : "false")
           << ",\"combust\":" << (pl.combust ? "true" : "false")
           << ",\"dignity\":" << pl.dignity_code << "}";
    }
    os << "],\"navamsha\":[";
    for (int i = 0; i < 9; ++i) {
        if (i > 0) os << ",";
        os << c.varga_rashis[5][i];
    }
    os << "],\"navamshaLagna\":" << c.varga_lagna_rashis[5] << ",\"shadbalaRupas\":[";
    for (int i = 0; i < 7; ++i) {
        if (i > 0) os << ",";
        os << sb.total_rupas[i];
    }
    os << "],\"sav\":[";
    for (int i = 0; i < 12; ++i) {
        if (i > 0) os << ",";
        os << sb.sarvashtakavarga[i];
    }
    os << "],\"vimshottari\":[";
    for (size_t i = 0; i < vim.size(); ++i) {
        if (i > 0) os << ",";
        os << "{\"lord\":" << vim[i].planet_or_lord << ",\"startJd\":" << vim[i].start_jd_ut << ",\"endJd\":" << vim[i].end_jd_ut << "}";
    }
    os << "],\"yogini\":[";
    for (size_t i = 0; i < yog.size(); ++i) {
        if (i > 0) os << ",";
        os << "{\"lord\":" << yog[i].planet_or_lord << ",\"startJd\":" << yog[i].start_jd_ut << ",\"endJd\":" << yog[i].end_jd_ut << "}";
    }
    os << "]}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeComputeAshtakoota(
    JNIEnv* env, jobject /*thiz*/,
    jdouble boyJdUt, jdouble girlJdUt,
    jdouble lat, jdouble lon
) {
    ObserverLocation loc{lat, lon, 1350.0, 5.75};
    auto boy = compute_kundali(boyJdUt, loc);
    auto girl = compute_kundali(girlJdUt, loc);
    auto r = compute_ashtakoota_milan(boy, girl);

    std::ostringstream os;
    os << "{\"varna\":" << r.varna << ",\"vashya\":" << r.vashya << ",\"tara\":" << r.tara
       << ",\"yoni\":" << r.yoni << ",\"maitri\":" << r.graha_maitri << ",\"gana\":" << r.gana
       << ",\"bhakoot\":" << r.bhakoot << ",\"nadi\":" << r.nadi << ",\"total\":" << r.total
       << ",\"nadiParihara\":" << (r.nadi_parihara ? "true" : "false")
       << ",\"bhakootParihara\":" << (r.bhakoot_parihara ? "true" : "false")
       << ",\"manglikBoy\":" << (r.manglik_boy ? "true" : "false")
       << ",\"manglikGirl\":" << (r.manglik_girl ? "true" : "false")
       << ",\"manglikCancelled\":" << (r.manglik_cancelled ? "true" : "false") << "}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeComputeVastuMagnetic(
    JNIEnv* env, jobject /*thiz*/,
    jdouble lat, jdouble lon, jdouble elev, jdouble decYear, jdouble rawAzimuth
) {
    auto v = compute_vastu_magnetic(lat, lon, elev, decYear, rawAzimuth);
    std::ostringstream os;
    os << "{\"declination\":" << v.declination_deg << ",\"inclination\":" << v.inclination_deg
       << ",\"totalNt\":" << v.total_intensity_nt << ",\"trueBearing\":" << v.true_bearing_deg
       << ",\"zone\":\"" << json_escape(v.vastu_zone) << "\"}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeScanCheenaGrayscale(
    JNIEnv* env, jobject /*thiz*/,
    jbyteArray grayBytes, jint width, jint height, jstring ocrHint
) {
    if (!grayBytes || width <= 0 || height <= 0 || width > 4096 || height > 4096) {
        return env->NewStringUTF("{\"error\":\"Invalid image bounds\"}");
    }
    jsize len = env->GetArrayLength(grayBytes);
    if (len < width * height) {
        return env->NewStringUTF("{\"error\":\"Truncated pixel buffer\"}");
    }
    std::vector<uint8_t> buf(static_cast<size_t>(len));
    env->GetByteArrayRegion(grayBytes, 0, len, reinterpret_cast<jbyte*>(buf.data()));
    std::string hint = jstring_to_std(env, ocrHint);

    auto scan = parse_cheena_grayscale(buf, width, height, hint);
    secure_zero(buf.data(), buf.size());
    secure_zero(hint.data(), hint.size());

    std::ostringstream os;
    os << "{\"gridDetected\":" << (scan.grid_detected ? "true" : "false")
       << ",\"confidence\":" << scan.confidence
       << ",\"bsYear\":" << scan.detected_bs_year
       << ",\"bsMonth\":" << scan.detected_bs_month
       << ",\"bsDay\":" << scan.detected_bs_day
       << ",\"notes\":\"" << json_escape(scan.audit_notes) << "\"}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jbyteArray JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeEncryptSpvault(
    JNIEnv* env, jobject /*thiz*/,
    jbyteArray plaintext, jstring passphrase, jbyteArray salt16, jbyteArray nonce12
) {
    if (!plaintext || !passphrase || !salt16 || !nonce12) return nullptr;
    if (env->GetArrayLength(salt16) != 16 || env->GetArrayLength(nonce12) != 12) return nullptr;

    jsize ptLen = env->GetArrayLength(plaintext);
    std::vector<uint8_t> pt(static_cast<size_t>(ptLen));
    if (ptLen > 0) env->GetByteArrayRegion(plaintext, 0, ptLen, reinterpret_cast<jbyte*>(pt.data()));

    uint8_t s[16]{}, n[12]{};
    env->GetByteArrayRegion(salt16, 0, 16, reinterpret_cast<jbyte*>(s));
    env->GetByteArrayRegion(nonce12, 0, 12, reinterpret_cast<jbyte*>(n));
    std::string pass = jstring_to_std(env, passphrase);

    auto blob = encrypt_spvault(pt, pass, s, n);
    secure_zero(pt.data(), pt.size());
    secure_zero(pass.data(), pass.size());

    jbyteArray out = env->NewByteArray(static_cast<jsize>(blob.size()));
    env->SetByteArrayRegion(out, 0, static_cast<jsize>(blob.size()), reinterpret_cast<const jbyte*>(blob.data()));
    return out;
}

JNIEXPORT jbyteArray JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeDecryptSpvault(
    JNIEnv* env, jobject /*thiz*/,
    jbyteArray blobBytes, jstring passphrase
) {
    if (!blobBytes || !passphrase) return nullptr;
    jsize len = env->GetArrayLength(blobBytes);
    if (len < 48) return nullptr;
    std::vector<uint8_t> blob(static_cast<size_t>(len));
    env->GetByteArrayRegion(blobBytes, 0, len, reinterpret_cast<jbyte*>(blob.data()));
    std::string pass = jstring_to_std(env, passphrase);

    std::vector<uint8_t> pt;
    bool ok = decrypt_spvault(blob, pass, pt);
    secure_zero(pass.data(), pass.size());
    if (!ok) return nullptr;

    jbyteArray out = env->NewByteArray(static_cast<jsize>(pt.size()));
    if (!pt.empty()) env->SetByteArrayRegion(out, 0, static_cast<jsize>(pt.size()), reinterpret_cast<const jbyte*>(pt.data()));
    secure_zero(pt.data(), pt.size());
    return out;
}

} // extern "C"
