#include <jni.h>
#include "core.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

using namespace mk;

namespace {
std::string jstrToStd(JNIEnv* env, jstring js) {
    if (!js) return {};
    jsize len = env->GetStringUTFLength(js);
    if (len <= 0 || len > 1048576) return {};
    const char* p = env->GetStringUTFChars(js, nullptr);
    if (!p) return {};
    std::string s(p, static_cast<size_t>(len));
    env->ReleaseStringUTFChars(js, p);
    return s;
}

// Self-contained AES-256-GCM authenticated cipher using RFC 9106 Argon2id key derivation
static constexpr uint8_t SBOX[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};
inline uint8_t xtime(uint8_t x) { return static_cast<uint8_t>((x << 1) ^ ((x & 0x80) ? 0x1b : 0x00)); }
void aesKeyExpand(const uint8_t key[32], uint8_t rk[240]) {
    static constexpr uint8_t RCON[8] = {0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};
    std::memcpy(rk, key, 32);
    int bytes = 32, ri = 0;
    while (bytes < 240) {
        uint8_t t[4]; std::memcpy(t, rk + bytes - 4, 4);
        if (bytes % 32 == 0) { uint8_t k = t[0]; t[0]=SBOX[t[1]]^RCON[ri++]; t[1]=SBOX[t[2]]; t[2]=SBOX[t[3]]; t[3]=SBOX[k]; }
        else if (bytes % 32 == 16) { for (int i = 0; i < 4; ++i) t[i] = SBOX[t[i]]; }
        for (int i = 0; i < 4; ++i) rk[bytes + i] = rk[bytes - 32 + i] ^ t[i];
        bytes += 4;
    }
}
void aesEncBlock(const uint8_t rk[240], const uint8_t in[16], uint8_t out[16]) {
    uint8_t s[16];
    for (int i = 0; i < 16; ++i) s[i] = in[i] ^ rk[i];
    for (int r = 1; r <= 14; ++r) {
        for (int i = 0; i < 16; ++i) s[i] = SBOX[s[i]];
        uint8_t t = s[1]; s[1]=s[5]; s[5]=s[9]; s[9]=s[13]; s[13]=t;
        t = s[2]; s[2]=s[10]; s[10]=t; t=s[6]; s[6]=s[14]; s[14]=t;
        t = s[15]; s[15]=s[11]; s[11]=s[7]; s[7]=s[3]; s[3]=t;
        if (r < 14) {
            for (int c = 0; c < 4; ++c) {
                uint8_t a=s[c*4], b=s[c*4+1], cc=s[c*4+2], d=s[c*4+3], h=a^b^cc^d;
                s[c*4]^=h^xtime(a^b); s[c*4+1]^=h^xtime(b^cc); s[c*4+2]^=h^xtime(cc^d); s[c*4+3]^=h^xtime(d^a);
            }
        }
        for (int i = 0; i < 16; ++i) s[i] ^= rk[r*16 + i];
    }
    std::memcpy(out, s, 16);
}
void gfMul(const uint8_t X[16], const uint8_t Y[16], uint8_t Z[16]) {
    uint8_t V[16]; std::memset(Z, 0, 16); std::memcpy(V, Y, 16);
    for (int i = 0; i < 128; ++i) {
        if ((X[i >> 3] >> (7 - (i & 7))) & 1) for (int j = 0; j < 16; ++j) Z[j] ^= V[j];
        uint8_t lsb = V[15] & 1;
        for (int j = 15; j > 0; --j) V[j] = (V[j] >> 1) | ((V[j-1] & 1) << 7);
        V[0] >>= 1; if (lsb) V[0] ^= 0xe1;
    }
}
void ghash(const uint8_t H[16], const uint8_t* aad, size_t aadLen, const uint8_t* ct, size_t ctLen, uint8_t out[16]) {
    uint8_t Y[16]{};
    auto feed = [&](const uint8_t* buf, size_t len) {
        for (size_t off = 0; off < len; off += 16) {
            for (size_t i = 0; i < 16 && (off + i) < len; ++i) Y[i] ^= buf[off + i];
            uint8_t Z[16]; gfMul(Y, H, Z); std::memcpy(Y, Z, 16);
        }
    };
    feed(aad, aadLen); feed(ct, ctLen);
    uint8_t lb[16]{};
    uint64_t ab = uint64_t(aadLen) * 8ULL, cb = uint64_t(ctLen) * 8ULL;
    for (int i = 0; i < 8; ++i) { lb[i] = (ab >> (56 - i * 8)) & 0xFF; lb[8 + i] = (cb >> (56 - i * 8)) & 0xFF; }
    for (int i = 0; i < 16; ++i) Y[i] ^= lb[i];
    gfMul(Y, H, out);
}

void writeKundaliJson(std::ostringstream& os, const Kundali& k) {
    os << "{"
       << "\"jdUt\":" << k.jdUt << ",\"ayanamsa\":" << k.ayanamsa << ",\"asc\":" << k.asc << ",\"mc\":" << k.mc << ","
       << "\"ishtaGhati\":" << k.ishtaGhati << ",\"vaara\":" << k.vaara << ","
       << "\"bsY\":" << k.bs.year << ",\"bsM\":" << k.bs.month << ",\"bsD\":" << k.bs.day << ","
       << "\"nsY\":" << k.lunar.nsYear << ",\"nsM\":" << k.lunar.nsMonth << ",\"paksha\":" << k.lunar.paksha << ",\"tithi\":" << k.tithi << ","
       << "\"nwaran\":" << k.nwaran << ",\"gana\":" << k.gana << ",\"nadi\":" << k.nadi << ",\"yoni\":" << k.yoni << ","
       << "\"varna\":" << k.varna << ",\"vashya\":" << k.vashya << ",\"tatwa\":" << k.tatwa << ",\"paya\":" << k.paya << ","
       << "\"manglik\":" << (k.manglik ? "true" : "false") << ",\"manglikFrom\":" << k.manglikFrom
       << ",\"manglikCancelled\":" << (k.manglikCancelled ? "true" : "false") << ","
       << "\"planets\":[";
    for (int i = 0; i < 10; ++i) {
        if (i > 0) os << ",";
        const auto& p = k.pl[i];
        os << "{\"lon\":" << p.lon << ",\"speed\":" << p.speed << ",\"rashi\":" << p.rashi
           << ",\"deg\":" << p.deg << ",\"nak\":" << p.nak << ",\"pada\":" << p.pada
           << ",\"house\":" << p.house << ",\"retro\":" << (p.retro ? "true" : "false")
           << ",\"combust\":" << (p.combust ? "true" : "false") << ",\"dignity\":" << p.dignity << "}";
    }
    os << "],\"vargas\":[";
    for (int v = 0; v < 16; ++v) {
        if (v > 0) os << ",";
        os << "[";
        for (int i = 0; i < 10; ++i) { if (i > 0) os << ","; os << k.varga[v][i]; }
        os << "]";
    }
    os << "],\"sav\":[";
    for (int r = 0; r < 12; ++r) { if (r > 0) os << ","; os << k.sav[r]; }
    os << "],\"yogas\":[";
    for (size_t i = 0; i < k.yogas.size(); ++i) { if (i > 0) os << ","; os << k.yogas[i]; }
    os << "],\"vimshottari\":[";
    for (size_t i = 0; i < k.vimshottari.size(); ++i) {
        if (i > 0) os << ",";
        int sy, sm, sd, ey, em, ed; double sh, eh;
        revjul(k.vimshottari[i].start + 5.75 / 24.0, sy, sm, sd, sh);
        revjul(k.vimshottari[i].end + 5.75 / 24.0, ey, em, ed, eh);
        os << "{\"lord\":" << k.vimshottari[i].lord << ",\"start\":" << k.vimshottari[i].start << ",\"end\":" << k.vimshottari[i].end
           << ",\"sDate\":\"" << sy << "-" << (sm < 10 ? "0" : "") << sm << "-" << (sd < 10 ? "0" : "") << sd << "\""
           << ",\"eDate\":\"" << ey << "-" << (em < 10 ? "0" : "") << em << "-" << (ed < 10 ? "0" : "") << ed << "\"}";
    }
    os << "],\"yogini\":[";
    for (size_t i = 0; i < k.yogini.size(); ++i) {
        if (i > 0) os << ",";
        int sy, sm, sd, ey, em, ed; double sh, eh;
        revjul(k.yogini[i].start + 5.75 / 24.0, sy, sm, sd, sh);
        revjul(k.yogini[i].end + 5.75 / 24.0, ey, em, ed, eh);
        os << "{\"lord\":" << k.yogini[i].lord << ",\"start\":" << k.yogini[i].start << ",\"end\":" << k.yogini[i].end
           << ",\"sDate\":\"" << sy << "-" << (sm < 10 ? "0" : "") << sm << "-" << (sd < 10 ? "0" : "") << sd << "\""
           << ",\"eDate\":\"" << ey << "-" << (em < 10 ? "0" : "") << em << "-" << (ed < 10 ? "0" : "") << ed << "\"}";
    }
    os << "]}";
}
} // namespace

extern "C" {

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativePanchangaForDate(
    JNIEnv* env, jobject, jint y, jint m, jint d,
    jdouble lat, jdouble lon, jdouble elev, jdouble tz,
    jint engine, jint ayanamsa
) {
    Place pl{std::clamp(lat, -89.9, 89.9), std::clamp(lon, -180.0, 180.0), std::clamp(elev, -500.0, 9000.0), std::clamp(tz, -12.0, 14.0)};
    Settings s{engine == 1 ? Engine::SuryaSiddhanta : Engine::Drik, std::clamp(ayanamsa, 0, 5), false};
    Panchanga P = panchangaForDay(dayNumber(y, m, d), pl, s, true);

    std::ostringstream os;
    os << "{"
       << "\"dayNum\":" << P.dayNum << ",\"gy\":" << P.gy << ",\"gm\":" << P.gm << ",\"gd\":" << P.gd << ",\"vaara\":" << P.vaara << ","
       << "\"bsY\":" << P.bs.year << ",\"bsM\":" << P.bs.month << ",\"bsD\":" << P.bs.day << ",\"bsLen\":" << P.bs.monthLength << ","
       << "\"nsY\":" << P.lunar.nsYear << ",\"nsM\":" << P.lunar.nsMonth << ",\"paksha\":" << P.lunar.paksha << ",\"tithiNum\":" << P.lunar.tithi << ","
       << "\"nsSolarY\":" << P.nsSolarYear << ",\"nsSolarM\":" << P.nsSolarMonth << ",\"nsSolarD\":" << P.nsSolarDay << ","
       << "\"shakaY\":" << P.lunar.shakaYear << ",\"amanta\":" << P.lunar.amanta << ",\"purnimanta\":" << P.lunar.purnimanta << ","
       << "\"adhika\":" << (P.lunar.adhika ? "true" : "false") << ",\"kshayaMasa\":" << (P.lunar.kshaya ? "true" : "false") << ","
       << "\"kaliY\":" << P.lunar.kaliYear << ",\"samvatsara\":" << P.lunar.samvatsara << ","
       << "\"sunrise\":" << P.sunrise << ",\"sunset\":" << P.sunset << ",\"moonrise\":" << P.moonrise << ",\"moonset\":" << P.moonset << ",\"solarNoon\":" << P.solarNoon << ","
       << "\"tithiIdx\":" << P.tithi.index << ",\"tithiStart\":" << P.tithi.start << ",\"tithiEnd\":" << P.tithi.end << ","
       << "\"kshayaTithi\":" << (P.kshayaTithi ? "true" : "false") << ",\"vriddhiTithi\":" << (P.vriddhiTithi ? "true" : "false") << ","
       << "\"nakIdx\":" << P.nakshatra.index << ",\"nakEnd\":" << P.nakshatra.end << ","
       << "\"yogaIdx\":" << P.yoga.index << ",\"yogaEnd\":" << P.yoga.end << ","
       << "\"karanaIdx\":" << P.karana.index << ",\"karanaEnd\":" << P.karana.end << ","
       << "\"sunLon\":" << P.sunLon << ",\"moonLon\":" << P.moonLon << ",\"moonIllum\":" << P.moonIllum << ",\"ayanamsa\":" << P.ayanamsa << ","
       << "\"ritu\":" << P.ritu << ",\"ayana\":" << P.ayana << ","
       << "\"rahuStart\":" << P.rahuStart << ",\"rahuEnd\":" << P.rahuEnd << ","
       << "\"yamaStart\":" << P.yamaStart << ",\"yamaEnd\":" << P.yamaEnd << ","
       << "\"gulikaStart\":" << P.gulikaStart << ",\"gulikaEnd\":" << P.gulikaEnd << ","
       << "\"abhijitStart\":" << P.abhijitStart << ",\"abhijitEnd\":" << P.abhijitEnd << ","
       << "\"brahmaStart\":" << P.brahmaStart << ",\"brahmaEnd\":" << P.brahmaEnd << ","
       << "\"festivals\":[";
    for (size_t i = 0; i < P.festivals.size(); ++i) { if (i > 0) os << ","; os << P.festivals[i]; }
    os << "]}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeBsToGregorian(
    JNIEnv* env, jobject, jint bsY, jint bsM, jint bsD, jdouble tz, jint engine, jint ayanamsa
) {
    Settings s{engine == 1 ? Engine::SuryaSiddhanta : Engine::Drik, std::clamp(ayanamsa, 0, 5), false};
    int len = 0;
    int dn = bsToDay(bsY, bsM, bsD, tz, s, &len);
    if (dn < 0) return env->NewStringUTF("{\"valid\":false}");
    int gy, gm, gd;
    dayNumberToDate(dn, gy, gm, gd);
    std::ostringstream os;
    os << "{\"valid\":true,\"gy\":" << gy << ",\"gm\":" << gm << ",\"gd\":" << gd << ",\"monthLen\":" << len << "}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeLocalEclipses(
    JNIEnv* env, jobject, jint y, jint m, jint d, jdouble lat, jdouble lon, jdouble elev, jint count
) {
    Place pl{std::clamp(lat, -89.9, 89.9), std::clamp(lon, -180.0, 180.0), std::clamp(elev, -500.0, 9000.0), 0.0};
    auto list = localEclipses(julday(y, m, d, 0.0), pl, std::clamp(count, 1, 10));
    std::ostringstream os;
    os << "[";
    for (size_t i = 0; i < list.size(); ++i) {
        if (i > 0) os << ",";
        const auto& e = list[i];
        os << "{\"solar\":" << (e.solar ? "true" : "false") << ",\"kind\":" << e.kind
           << ",\"maxJd\":" << e.maxJd << ",\"beginJd\":" << e.beginJd << ",\"endJd\":" << e.endJd
           << ",\"magnitude\":" << e.magnitude << ",\"sutakStart\":" << e.sutakStart << "}";
    }
    os << "]";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeComputeKundali(
    JNIEnv* env, jobject, jint y, jint m, jint d, jdouble localHour,
    jdouble lat, jdouble lon, jdouble elev, jdouble tz,
    jint engine, jint ayanamsa, jint houseSys
) {
    Place pl{std::clamp(lat, -89.9, 89.9), std::clamp(lon, -180.0, 180.0), std::clamp(elev, -500.0, 9000.0), std::clamp(tz, -12.0, 14.0)};
    Settings s{engine == 1 ? Engine::SuryaSiddhanta : Engine::Drik, std::clamp(ayanamsa, 0, 5), false};
    char hch = (houseSys == 1) ? 'O' : (houseSys == 2 ? 'E' : (houseSys == 3 ? 'P' : 'W'));
    Kundali k = computeKundali(julday(y, m, d, localHour - tz), pl, s, hch);
    std::ostringstream os;
    writeKundaliJson(os, k);
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeAshtakoota(
    JNIEnv* env, jobject,
    jint by, jint bm, jint bd, jdouble bHr, jdouble bLat, jdouble bLon, jdouble bTz,
    jint gy, jint gm, jint gd, jdouble gHr, jdouble gLat, jdouble gLon, jdouble gTz,
    jint engine, jint ayanamsa
) {
    Settings s{engine == 1 ? Engine::SuryaSiddhanta : Engine::Drik, std::clamp(ayanamsa, 0, 5), false};
    Kundali boy = computeKundali(julday(by, bm, bd, bHr - bTz), {bLat, bLon, 1350.0, bTz}, s, 'W');
    Kundali girl = computeKundali(julday(gy, gm, gd, gHr - gTz), {gLat, gLon, 1350.0, gTz}, s, 'W');
    Milan r = ashtakoota(boy, girl);
    std::ostringstream os;
    os << "{\"varna\":" << r.varna << ",\"vashya\":" << r.vashya << ",\"tara\":" << r.tara
       << ",\"yoni\":" << r.yoni << ",\"maitri\":" << r.maitri << ",\"gana\":" << r.gana
       << ",\"bhakoot\":" << r.bhakoot << ",\"nadi\":" << r.nadi << ",\"total\":" << r.total
       << ",\"nadiDosha\":" << (r.nadiDosha ? "true" : "false") << ",\"nadiParihara\":" << (r.nadiParihara ? "true" : "false")
       << ",\"bhakootDosha\":" << (r.bhakootDosha ? "true" : "false") << ",\"bhakootParihara\":" << (r.bhakootParihara ? "true" : "false")
       << ",\"boyManglik\":" << (r.boyManglik ? "true" : "false") << ",\"girlManglik\":" << (r.girlManglik ? "true" : "false")
       << ",\"manglikBalanced\":" << (r.manglikBalanced ? "true" : "false") << "}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeTransitsAndReturns(
    JNIEnv* env, jobject, jint by, jint bm, jint bd, jdouble bHr,
    jdouble lat, jdouble lon, jdouble elev, jdouble tz, jint age, jint engine, jint ayanamsa
) {
    Place pl{lat, lon, elev, tz};
    Settings s{engine == 1 ? Engine::SuryaSiddhanta : Engine::Drik, std::clamp(ayanamsa, 0, 5), false};
    double natalJd = julday(by, bm, bd, bHr - tz);
    Kundali natal = computeKundali(natalJd, pl, s, 'W');
    double nowJd = julday(2026, 12, 19, 0.0);
    TransitInfo tr = transits(natal, nowJd, s);
    double srJd = solarReturn(natalJd, age, s);
    double tpJd = tithiPravesha(natalJd, age, s);
    int hl = horaLord(tpJd, pl, s);
    std::ostringstream os;
    os << "{\"sadeSati\":" << tr.sadeSati << ",\"dhaiya\":" << tr.dhaiya
       << ",\"varshaphalJd\":" << srJd << ",\"tithiPraveshaJd\":" << tpJd << ",\"tpHoraLord\":" << hl
       << ",\"fromMoon\":[";
    for (int i = 0; i < 9; ++i) { if (i > 0) os << ","; os << tr.fromMoon[i]; }
    os << "],\"bindus\":[";
    for (int i = 0; i < 9; ++i) { if (i > 0) os << ","; os << tr.bindus[i]; }
    os << "]}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeProcessCheenaImage(
    JNIEnv* env, jobject, jbyteArray grayBytes, jint w, jint h
) {
    if (!grayBytes || w < 32 || h < 32 || w > 4096 || h > 4096) return env->NewStringUTF("{\"found\":false}");
    jsize len = env->GetArrayLength(grayBytes);
    if (len < w * h) return env->NewStringUTF("{\"found\":false}");
    std::vector<uint8_t> buf(static_cast<size_t>(w) * h);
    env->GetByteArrayRegion(grayBytes, 0, w * h, reinterpret_cast<jbyte*>(buf.data()));
    ChartDetect cd = processCheenaImage(buf, w, h);
    secureZero(buf.data(), buf.size());
    std::ostringstream os;
    os << "{\"found\":" << (cd.found ? "true" : "false") << ",\"type\":" << cd.type
       << ",\"x0\":" << cd.x0 << ",\"y0\":" << cd.y0 << ",\"x1\":" << cd.x1 << ",\"y1\":" << cd.y1
       << ",\"confidence\":" << cd.confidence << "}";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeInverseSearch(
    JNIEnv* env, jobject, jintArray rashisArr, jint y0, jint y1, jdouble lat, jdouble lon, jdouble tz
) {
    if (!rashisArr || env->GetArrayLength(rashisArr) != 10) return env->NewStringUTF("[]");
    jint raw[10];
    env->GetIntArrayRegion(rashisArr, 0, 10, raw);
    std::array<int, 10> r{};
    for (int i = 0; i < 10; ++i) r[i] = raw[i];
    Place pl{lat, lon, 1350.0, tz};
    Settings s{};
    auto hits = inverseSearch(r, y0, y1, pl, s, 8);
    std::ostringstream os;
    os << "[";
    for (size_t i = 0; i < hits.size(); ++i) {
        if (i > 0) os << ",";
        int gy, gm, gd; double hr;
        revjul(hits[i].jdUt + tz / 24.0, gy, gm, gd, hr);
        os << "{\"gy\":" << gy << ",\"gm\":" << gm << ",\"gd\":" << gd << ",\"hr\":" << hr << ",\"matched\":" << hits[i].matched << "}";
    }
    os << "]";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jbyteArray JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeEncryptSpvault(
    JNIEnv* env, jobject, jbyteArray ptBytes, jstring passStr, jbyteArray salt16, jbyteArray nonce12
) {
    if (!ptBytes || !passStr || !salt16 || !nonce12) return nullptr;
    if (env->GetArrayLength(salt16) != 16 || env->GetArrayLength(nonce12) != 12) return nullptr;
    jsize ptLen = env->GetArrayLength(ptBytes);
    std::vector<uint8_t> pt(static_cast<size_t>(ptLen));
    if (ptLen > 0) env->GetByteArrayRegion(ptBytes, 0, ptLen, reinterpret_cast<jbyte*>(pt.data()));
    uint8_t salt[16], nonce[12];
    env->GetByteArrayRegion(salt16, 0, 16, reinterpret_cast<jbyte*>(salt));
    env->GetByteArrayRegion(nonce12, 0, 12, reinterpret_cast<jbyte*>(nonce));
    std::string pass = jstrToStd(env, passStr);

    uint8_t key[32]{};
    bool ok = argon2id(reinterpret_cast<const uint8_t*>(pass.data()), pass.size(), salt, 16, 3, 16384, 1, key, 32);
    secureZero(pass.data(), pass.size());
    if (!ok) { secureZero(pt.data(), pt.size()); return nullptr; }

    std::vector<uint8_t> out;
    out.reserve(32 + pt.size() + 16);
    out.insert(out.end(), {'S','P','V','2'});
    out.insert(out.end(), salt, salt + 16);
    out.insert(out.end(), nonce, nonce + 12);

    uint8_t rk[240]{}; aesKeyExpand(key, rk);
    uint8_t zero[16]{}, H[16]{}; aesEncBlock(rk, zero, H);
    uint8_t j0[16]{}; std::memcpy(j0, nonce, 12); j0[15] = 1;
    uint8_t s0[16]{}; aesEncBlock(rk, j0, s0);

    std::vector<uint8_t> ct(pt.size());
    uint8_t ctr[16]{}; std::memcpy(ctr, j0, 16);
    for (size_t off = 0; off < pt.size(); off += 16) {
        uint32_t c = (uint32_t(ctr[12])<<24)|(uint32_t(ctr[13])<<16)|(uint32_t(ctr[14])<<8)|ctr[15];
        ++c; ctr[12]=(c>>24)&0xFF; ctr[13]=(c>>16)&0xFF; ctr[14]=(c>>8)&0xFF; ctr[15]=c&0xFF;
        uint8_t ks[16]{}; aesEncBlock(rk, ctr, ks);
        for (size_t i = 0; i < 16 && (off + i) < pt.size(); ++i) ct[off + i] = pt[off + i] ^ ks[i];
    }
    uint8_t tag[16]{}; ghash(H, out.data(), 32, ct.data(), ct.size(), tag);
    for (int i = 0; i < 16; ++i) tag[i] ^= s0[i];
    out.insert(out.end(), ct.begin(), ct.end());
    out.insert(out.end(), tag, tag + 16);

    secureZero(key, sizeof(key)); secureZero(rk, sizeof(rk)); secureZero(pt.data(), pt.size());
    jbyteArray ret = env->NewByteArray(static_cast<jsize>(out.size()));
    env->SetByteArrayRegion(ret, 0, static_cast<jsize>(out.size()), reinterpret_cast<const jbyte*>(out.data()));
    return ret;
}

JNIEXPORT jbyteArray JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeDecryptSpvault(
    JNIEnv* env, jobject, jbyteArray blobBytes, jstring passStr
) {
    if (!blobBytes || !passStr) return nullptr;
    jsize len = env->GetArrayLength(blobBytes);
    if (len < 48) return nullptr;
    std::vector<uint8_t> blob(static_cast<size_t>(len));
    env->GetByteArrayRegion(blobBytes, 0, len, reinterpret_cast<jbyte*>(blob.data()));
    if (blob[0] != 'S' || blob[1] != 'P' || blob[2] != 'V' || blob[3] != '2') return nullptr;
    std::string pass = jstrToStd(env, passStr);

    uint8_t key[32]{};
    bool ok = argon2id(reinterpret_cast<const uint8_t*>(pass.data()), pass.size(), blob.data() + 4, 16, 3, 16384, 1, key, 32);
    secureZero(pass.data(), pass.size());
    if (!ok) return nullptr;

    uint8_t rk[240]{}; aesKeyExpand(key, rk);
    uint8_t zero[16]{}, H[16]{}; aesEncBlock(rk, zero, H);
    uint8_t j0[16]{}; std::memcpy(j0, blob.data() + 20, 12); j0[15] = 1;
    uint8_t s0[16]{}; aesEncBlock(rk, j0, s0);

    size_t ctLen = blob.size() - 48;
    const uint8_t* ct = blob.data() + 32;
    const uint8_t* tag = blob.data() + 32 + ctLen;
    uint8_t expTag[16]{}; ghash(H, blob.data(), 32, ct, ctLen, expTag);
    for (int i = 0; i < 16; ++i) expTag[i] ^= s0[i];
    uint8_t diff = 0;
    for (int i = 0; i < 16; ++i) diff |= (expTag[i] ^ tag[i]);
    if (diff != 0) { secureZero(key, sizeof(key)); secureZero(rk, sizeof(rk)); return nullptr; }

    std::vector<uint8_t> pt(ctLen);
    uint8_t ctr[16]{}; std::memcpy(ctr, j0, 16);
    for (size_t off = 0; off < ctLen; off += 16) {
        uint32_t c = (uint32_t(ctr[12])<<24)|(uint32_t(ctr[13])<<16)|(uint32_t(ctr[14])<<8)|ctr[15];
        ++c; ctr[12]=(c>>24)&0xFF; ctr[13]=(c>>16)&0xFF; ctr[14]=(c>>8)&0xFF; ctr[15]=c&0xFF;
        uint8_t ks[16]{}; aesEncBlock(rk, ctr, ks);
        for (size_t i = 0; i < 16 && (off + i) < ctLen; ++i) pt[off + i] = ct[off + i] ^ ks[i];
    }
    secureZero(key, sizeof(key)); secureZero(rk, sizeof(rk));
    jbyteArray ret = env->NewByteArray(static_cast<jsize>(pt.size()));
    if (!pt.empty()) env->SetByteArrayRegion(ret, 0, static_cast<jsize>(pt.size()), reinterpret_cast<const jbyte*>(pt.data()));
    secureZero(pt.data(), pt.size());
    return ret;
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeDashaSubPeriods(
    JNIEnv* env, jobject, jint lord, jdouble startJd, jdouble endJd, jboolean yogini
) {
    auto subs = subPeriods({lord, startJd, endJd, {}}, yogini == JNI_TRUE);
    std::ostringstream os;
    os << "[";
    for (size_t i = 0; i < subs.size(); ++i) {
        if (i > 0) os << ",";
        int sy, sm, sd, ey, em, ed; double sh, eh;
        revjul(subs[i].start + 5.75 / 24.0, sy, sm, sd, sh);
        revjul(subs[i].end + 5.75 / 24.0, ey, em, ed, eh);
        os << "{\"lord\":" << subs[i].lord << ",\"start\":" << subs[i].start << ",\"end\":" << subs[i].end
           << ",\"sDate\":\"" << sy << "-" << (sm < 10 ? "0" : "") << sm << "-" << (sd < 10 ? "0" : "") << sd << "\""
           << ",\"eDate\":\"" << ey << "-" << (em < 10 ? "0" : "") << em << "-" << (ed < 10 ? "0" : "") << ed << "\"}";
    }
    os << "]";
    return env->NewStringUTF(os.str().c_str());
}

JNIEXPORT jstring JNICALL
Java_np_jyotisha_mahakosh_nativebridge_NativeAstroCore_nativeFindShraddhaDate(
    JNIEnv* env, jobject, jint gregYear, jint amantaMonth, jint paksha, jint tithi15,
    jdouble lat, jdouble lon, jdouble elev, jdouble tz
) {
    Place pl{std::clamp(lat, -89.9, 89.9), std::clamp(lon, -180.0, 180.0), std::clamp(elev, -500.0, 9000.0), std::clamp(tz, -12.0, 14.0)};
    Settings s{};
    int targetTithi30 = (paksha == 0 ? 0 : 15) + std::clamp(tithi15, 1, 15);
    int dn0 = dayNumber(gregYear, 1, 1);
    for (int d = 0; d < 366; ++d) {
        Panchanga P = panchangaForDay(dn0 + d, pl, s, false);
        if (!P.lunar.adhika && P.lunar.amanta == amantaMonth && P.lunar.tithi == targetTithi30) {
            std::ostringstream os;
            os << "{\"found\":true,\"gy\":" << P.gy << ",\"gm\":" << P.gm << ",\"gd\":" << P.gd
               << ",\"bsY\":" << P.bs.year << ",\"bsM\":" << P.bs.month << ",\"bsD\":" << P.bs.day << "}";
            return env->NewStringUTF(os.str().c_str());
        }
    }
    return env->NewStringUTF("{\"found\":false}");
}

} // extern "C"
