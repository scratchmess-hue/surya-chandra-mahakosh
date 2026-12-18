# सूर्य-चन्द्र पञ्चाङ्ग तथा ज्योतिष महाकोश (Surya-Chandra Panchanga & Jyotisha Mahakosh)

A 100% offline, privacy-hardened, zero-network Hindu & Nepali astronomical platform built with a **C++20 native core (Android NDK + JNI)** and **Kotlin + Jetpack Compose ("Himal-Dhaka UI")**.

---

## 1. Architecture Overview

- **Zero-Network Privacy by Design**: `AndroidManifest.xml` declares **no** `INTERNET` or `ACCESS_NETWORK_STATE` permissions, `android:allowBackup="false"`, and strict `backup_rules.xml` / `data_extraction_rules.xml`.
- **C++20 Astronomical Core (`app/src/main/cpp/`)**:
  - **Dual Ephemeris Engines**:
    - *Drik Ganita* (VSOP87 + ELP2000-82B + IAU 2000B Nutation + NASA Espenak/Meeus $\Delta T$).
    - *Classical Surya Siddhanta* (Kali Ahargana + Manda & Shighra epicycles).
  - **Unified Solar & Lunar Calendars (`solar_lunar_calendar.cpp`)**:
    - Hybrid Bikram Sambat (NPBS verified civil table + exact astronomical Mesha Sankranti solver).
    - Authentic Amanta Nepal Sambat (epoch 20 Oct 879 CE, *Thwa*/*Ga*, *Anala*/*Nhanla*) + Solar Nepal Sambat (NSSC) + Shaka Sambat (Purnimanta & Amanta) with Adhika/Kshaya Masa detection.
  - **Panchanga, Rise/Set & Eclipses (`panchanga_eclipses.cpp`)**:
    - Topocentric Sunrise, Sunset, Moonrise, Moonset, Solar Noon with atmospheric refraction & elevation dip.
    - Brent root-finder solving Tithi, Nakshatra, Yoga, and Karana transitions to $\le 1\text{ s}$ precision, plus Dinamana Muhurtas (Rahu Kalam, Yamaganda, Gulika, Abhijit, Brahma) and Solar/Lunar Eclipses.
  - **Kundali, 16 Shodashvargas, Shadbala & Dashas (`kundali_varga.cpp`, `shadbala_ashtakavarga.cpp`, `dasha_returns.cpp`)**:
    - Lagna, Chandra & Surya Kundali, Sudarshana Chakra, all 16 Shodashvarga charts (D1..D60), 6-fold Shadbala, Bhinnashtakavarga/Sarvashtakavarga, Jaimini Charakarakas, Vimshottari (5 levels), Yogini (36y), Ashtottari (108y), Chara Dasha, Varshaphal (Solar Return), and Tithi Pravesha (Lunar Return).
  - **Ashtakoota Milan & WMM2025 Vastu (`compatibility_muhurta.cpp`, `wmm_vastu.cpp`)**:
    - 36-point Ashtakoota with Parihara & Manglik rules, Shraddha Tithi, and offline World Magnetic Model (WMM2025) true-north declination.
  - **Offline Cheena Scanner & Inverse Ephemeris (`cheena_cv_parser.cpp`)**:
    - Sauvola adaptive binarization for Lokta paper, Diamond Kundali grid detector, and Inverse Ephemeris Search.
  - **Cryptographic Vault (`vault_crypto.cpp` + `KeystoreCryptoManager.kt`)**:
    - StrongBox / TEE Android Keystore AES-256-GCM at rest + native C++20 Argon2id KDF + AES-256-GCM `.spvault` offline backup/restore + `FLAG_SECURE` + `BiometricPrompt`.

---

## 2. Building & Testing

### Run C++20 Native Unit Tests & Build Signed APK (On-Device / Linux)
```bash
python3 tools/build_mahakosh_apk.py
```
Outputs:
- `dist/SuryaChandraMahakosh-v1.0.0.apk` (also copied to `/sdcard/Download/SuryaChandraMahakosh-v1.0.0.apk`)
- `dist/playstore_icon_512.png`
- `dist/feature_graphic_1024x500.png`

### Standard Gradle / Android Studio Build
Open the project root in Android Studio (AGP 8.7+, NDK 27, CMake 3.22.1) and build `:app:assembleRelease`.
