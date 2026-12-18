# Complete Tutorial: Surya-Chandra Panchanga & Jyotisha Mahakosh (`np.jyotisha.mahakosh`)

This guide documents the production architecture, C++20 native core (`Swiss Ephemeris` + `Argon2id`), StrongBox security, and **Himal-Dhaka** Jetpack Compose UI.

---

## 1. Zero-Network Privacy & Cryptography
1. **Zero Network Attack Surface**: `AndroidManifest.xml` omits `INTERNET` and `ACCESS_NETWORK_STATE`, sets `android:allowBackup="false"`, and excludes all files/databases in `backup_rules.xml` and `data_extraction_rules.xml`.
2. **Hardware-Backed Keystore (`KeystoreCryptoManager.kt`)**: Generates a 256-bit AES-GCM master key in Android Keystore with `setIsStrongBoxBacked(true)` (with graceful TEE fallback).
3. **Portable `.spvault` Backup (`kdf.cpp` + `jni_bridge.cpp`)**:
   - Derives a 256-bit key using the official **PHC RFC 9106 Argon2id** implementation (`third_party/argon2`).
   - Encrypts and authenticates the vault payload using **AES-256-GCM** (`"SPV2"` header + 16-byte salt + 12-byte nonce + 16-byte GHASH tag) and wipes all sensitive buffers with `secureZero()`.
4. **Screen Privacy (`BiometricGate.kt`)**: Enables `WindowManager.LayoutParams.FLAG_SECURE` by default in `MainActivity.kt`.

---

## 2. C++20 Native Core (`app/src/main/cpp/`)
- **`astro.cpp`**: Wraps `third_party/swisseph` (`SEFLG_MOSEPH | SEFLG_SIDEREAL | SEFLG_SPEED`) for Sun, Moon, Mars, Mercury, Jupiter, Venus, Saturn, Rahu, Ketu, Ascendant, House Cusps (`W`/`O`/`E`/`P`), Rise/Set (`swe_rise_trans`), and 6 Ayanamsas, alongside a complete Classical Surya Siddhanta engine.
- **`calendar.cpp`**: Computes Bikram Sambat from exact sidereal Sankrantis (`bsFromDay` / `bsToDay`), Nepal Sambat (Lunar + Solar), Shaka Sambat (Amanta/Purnimanta), Adhika/Kshaya Masa, Festivals, Muhurtas, and local Solar/Lunar Eclipses (`swe_sol_eclipse_when_loc` / `swe_lun_eclipse_when_loc`).
- **`jyotish.cpp`**: Computes all 16 Shodashvarga divisional charts (`D1–D60`), Bhinnashtakavarga/Sarvashtakavarga, Vimshottari & Yogini Dashas, Classical Yogas, Manglik balance, Ashtakoota Milan, Gochar/Sade Sati/Dhaiya, Varshaphal, Tithi Pravesha, and Inverse Ephemeris Search.
- **`imageproc.cpp`**: Integral-image Sauvola adaptive binarisation and Diamond/Square chart detection for scanned Cheenas.

---

## 3. Building & Verifying
```bash
cd surya-chandra-mahakosh
python3 tools/build_mahakosh_apk.py
```
This compiles and runs `test_mk_core` (native C++20 + SwissEph + Argon2id unit tests), builds `lib/arm64-v8a/libsuryachandra.so`, compiles Kotlin + Jetpack Compose, dexes with D8, and signs `dist/SuryaChandraMahakosh-v1.0.0.apk` with `apksig` (v2/v3).
