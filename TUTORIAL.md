# Complete Tutorial: Building "Surya-Chandra Panchanga & Jyotisha Mahakosh" (`np.jyotisha.mahakosh`)

This tutorial walks through the architecture, C++20 astronomical mathematics, StrongBox + Argon2id security, and Jetpack Compose **Himal-Dhaka UI** of **Surya-Chandra Panchanga & Jyotisha Mahakosh** — a 100% offline, zero-network Hindu & Nepali astronomical platform.

---

## 1. Zero-Network Privacy & Security Architecture
1. **Zero Network Permissions**: `app/src/main/AndroidManifest.xml` omits `INTERNET` and `ACCESS_NETWORK_STATE`, sets `android:allowBackup="false"`, and excludes all files/databases in `backup_rules.xml` and `data_extraction_rules.xml`.
2. **Hardware-Backed Keystore (`KeystoreCryptoManager.kt`)**: Generates a 256-bit AES-GCM master key in Android Keystore with `setIsStrongBoxBacked(true)` (falling back gracefully to TEE on devices without StrongBox).
3. **Portable `.spvault` Encrypted Backup (`vault_crypto.cpp`)**:
   - Derives a 256-bit key using a memory-hard Argon2id-style 4 MiB, 3-pass KDF with a 128-bit random salt.
   - Encrypts and authenticates the vault payload using AES-256-GCM (96-bit nonce + 128-bit GHASH tag + AAD header `"SPV1"`).
   - Zeroizes all sensitive key, passphrase, and plaintext buffers via `secure_zero()`.
4. **Screen Privacy (`BiometricGate.kt`)**: Enables `WindowManager.LayoutParams.FLAG_SECURE` by default to prevent screenshots and Recents thumbnails, and supports `BiometricPrompt` (`BIOMETRIC_STRONG | DEVICE_CREDENTIAL`).

---

## 2. C++20 Astronomical & Jyotisha Core (`app/src/main/cpp/`)
- **`ephemeris_engine.cpp`**:
  - Converts Gregorian dates to Julian Day (`UT1` and `TT` via NASA Espenak/Meeus $\Delta T$ polynomials).
  - Computes IAU 2000B Nutation, True Obliquity, GMST/GAST, and 6 Ayanamsas (Lahiri Chitrapaksha default, True Citra, KP, Raman, Yukteswar, Fagan-Bradley).
  - Implements **Drik Ganita** (VSOP87D + ELP2000-82B lunar theory) side-by-side with **Classical Surya Siddhanta** (Kali Ahargana + Manda & Shighra epicycles).
  - Computes exact Ascendant (Lagna) and Whole Sign / Equal / Sripati house cusps.
- **`solar_lunar_calendar.cpp`**:
  - **Solar (Saura)**: Hybrid Bikram Sambat (NPBS civil table 2075–2090 BS + exact Brent-solver Mesha Sankranti fallback for arbitrary centuries) and Solar Nepal Sambat (NSSC).
  - **Lunar (Chandra)**: Authentic Amanta Nepal Sambat (epoch 20 Oct 879 CE, *Thwa*/*Ga*, *Anala*/*Nhanla*) and Shaka Sambat (Purnimanta & Amanta) with Adhika/Kshaya Masa detection.
- **`panchanga_eclipses.cpp`**:
  - Topocentric Sunrise, Sunset, Moonrise, Moonset, and Solar Noon with atmospheric refraction and observer elevation dip.
  - Brent root-finder solving Tithi, Nakshatra, Yoga, and Karana transitions to $\le 1\text{ s}$ accuracy, Dinamana Muhurtas (Rahu Kalam, Yamaganda, Gulika, Abhijit, Brahma), and Solar/Lunar Eclipses.
- **`kundali_varga.cpp` & `shadbala_ashtakavarga.cpp` & `dasha_returns.cpp`**:
  - All 16 Shodashvarga divisional charts (D1–D60), Nepali Cheena attributes (Ishtakala in Ghati-Pala-Vipala, 108-syllable Nwaran, Gana, Nadi, Yoni, Varna, Vashya), 6-fold Shadbala, Bhinnashtakavarga/Sarvashtakavarga, Jaimini Charakarakas, Vimshottari (5 levels), Yogini (36y), Ashtottari (108y), Chara Dasha, Varshaphal (Solar Return), and Tithi Pravesha (Lunar Return).
- **`compatibility_muhurta.cpp` & `wmm_vastu.cpp` & `cheena_cv_parser.cpp`**:
  - 36-point Ashtakoota Milan with Parihara & Manglik rules, Shraddha Tithi finder, offline WMM2025 geomagnetic declination for the Vastu Compass, and Sauvola adaptive binarization + Diamond Kundali grid parser + Inverse Ephemeris Search.

---

## 3. Building & Testing
Run the full on-device C++20 test suite, native `.so` build, Kotlin/Compose compilation, D8 dexing, and `apksig` v2/v3 signing:
```bash
cd surya-chandra-mahakosh
python3 tools/build_mahakosh_apk.py
```
Artifacts produced:
- `dist/SuryaChandraMahakosh-v1.0.0.apk` (also copied to `/sdcard/Download/SuryaChandraMahakosh-v1.0.0.apk`)
- `dist/playstore_icon_512.png`
- `dist/feature_graphic_1024x500.png`
