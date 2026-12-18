# सूर्य-चन्द्र पञ्चाङ्ग तथा ज्योतिष महाकोश (Surya-Chandra Panchanga & Jyotisha Mahakosh)

A 100% offline, privacy-hardened Hindu & Nepali astronomical platform built with a **C++20 native core (Swiss Ephemeris Moshier + RFC 9106 Argon2id + JNI)** and **Kotlin + Jetpack Compose ("Himal-Dhaka UI")**.

---

## Architecture & Verified Modules

- **Zero-Network Privacy by Design**: `AndroidManifest.xml` declares **no** `INTERNET` or `ACCESS_NETWORK_STATE` permissions, `android:allowBackup="false"`, and strict `backup_rules.xml` / `data_extraction_rules.xml`.
- **C++20 Astronomical & Jyotisha Core (`app/src/main/cpp/`)**:
  - **`astro.cpp` (`third_party/swisseph`)**: Official Swiss Ephemeris (`swe_calc_ut`, `swe_houses_ex`, `swe_rise_trans`, `swe_get_ayanamsa_ex_ut`) in built-in Moshier analytical mode + full Classical Surya Siddhanta (Kali Ahargana + Manda & Shighra epicycles).
  - **`calendar.cpp`**: Astronomical Bikram Sambat Sankranti solver (`bsFromDay` / `bsToDay`), Nepal Sambat (Lunar Amanta + Solar NSSC), Shaka Sambat (Purnimanta & Amanta), Adhika/Kshaya Masa, Festival rules, Muhurtas (Rahu Kalam, Yamaganda, Gulika, Abhijit, Brahma), and Swiss Ephemeris local Solar/Lunar Eclipses (`swe_sol_eclipse_when_loc` / `swe_lun_eclipse_when_loc`).
  - **`jyotish.cpp`**: 16 Shodashvarga charts (`D1–D60`), Bhinnashtakavarga / Sarvashtakavarga, Vimshottari & Yogini Dashas, Classical Yogas, Manglik balance, Ashtakoota 36-point Milan, Gochar/Sade Sati/Dhaiya, Varshaphal (Solar Return), Tithi Pravesha (Lunar Return), and Inverse Ephemeris Search.
  - **`imageproc.cpp`**: Integral-image Sauvola adaptive binarisation + North-Indian Diamond / South-Indian Square chart detector.
  - **`kdf.cpp` (`third_party/argon2`) + `jni_bridge.cpp`**: Official RFC 9106 Argon2id KDF + AES-256-GCM `.spvault` encryption with `secureZero()`.
- **Kotlin + Jetpack Compose UI (`app/src/main/java/np/jyotisha/mahakosh/`)**:
  - **5 Interactive Tabs**: `PatroScreen` (Panchanga, Festivals, BS↔AD Converter, Eclipses), `KundaliScreen` (16 Vargas, 4 House Systems, Diamond/South/Sudarshana Canvas, PDF Export, StrongBox Vault), `CalculatorsScreen` (Editable Ashtakoota Milan, Gochar/Returns, Android `GeomagneticField` WMM Vastu Compass), `ScannerScreen` (Camera/Gallery Cheena scan, Inverse Ephemeris Search, Argon2id `.spvault` Vault), `VedicMathScreen` (6 Modules, Step-by-Step Sutra Canvas, Speed Mastery Arena, Jyotisha Ganita Lab).

---

## Building & Testing

```bash
cd surya-chandra-mahakosh
python3 tools/build_mahakosh_apk.py
```

Outputs:
- `dist/SuryaChandraMahakosh-v1.0.0.apk` (also copied to `/sdcard/Download/SuryaChandraMahakosh-v1.0.0.apk`)
- `dist/playstore_icon_512.png`
- `dist/feature_graphic_1024x500.png`
