#!/usr/bin/env python3
"""Build offline SQLite geospatial DB of Nepal Palikas & Global Cities."""

from __future__ import annotations

import sqlite3
from pathlib import Path

DB_PATH = Path(__file__).resolve().parent.parent / "app/src/main/assets/geo/nepal_world_cities.db"

# Representative Nepal 7 Provinces / 77 Districts & Major Palikas + Global Cities
CITIES = [
    # Nepal (Bagmati, Gandaki, Koshi, Madhesh, Lumbini, Karnali, Sudurpashchim)
    ("Kathmandu Metropolitan", "Nepal", "Bagmati", 27.7172, 85.3240, 1350.0, 5.75, "Asia/Kathmandu"),
    ("Lalitpur Metropolitan", "Nepal", "Bagmati", 27.6644, 85.3188, 1330.0, 5.75, "Asia/Kathmandu"),
    ("Bhaktapur Municipality", "Nepal", "Bagmati", 27.6710, 85.4298, 1401.0, 5.75, "Asia/Kathmandu"),
    ("Pokhara Metropolitan", "Nepal", "Gandaki", 28.2096, 83.9856, 822.0, 5.75, "Asia/Kathmandu"),
    ("Biratnagar Metropolitan", "Nepal", "Koshi", 26.4525, 87.2718, 72.0, 5.75, "Asia/Kathmandu"),
    ("Birgunj Metropolitan", "Nepal", "Madhesh", 27.0104, 84.8777, 80.0, 5.75, "Asia/Kathmandu"),
    ("Bharatpur Metropolitan", "Nepal", "Bagmati", 27.6833, 84.4333, 208.0, 5.75, "Asia/Kathmandu"),
    ("Janakpurdham Sub-Metro", "Nepal", "Madhesh", 26.7271, 85.9407, 74.0, 5.75, "Asia/Kathmandu"),
    ("Dharan Sub-Metro", "Nepal", "Koshi", 26.8125, 87.2833, 349.0, 5.75, "Asia/Kathmandu"),
    ("Butwal Sub-Metro", "Nepal", "Lumbini", 27.7006, 83.4484, 183.0, 5.75, "Asia/Kathmandu"),
    ("Nepalgunj Sub-Metro", "Nepal", "Lumbini", 28.0500, 81.6167, 150.0, 5.75, "Asia/Kathmandu"),
    ("Dhangadhi Sub-Metro", "Nepal", "Sudurpashchim", 28.7014, 80.5897, 170.0, 5.75, "Asia/Kathmandu"),
    ("Hetauda Sub-Metro", "Nepal", "Bagmati", 27.4284, 85.0322, 474.0, 5.75, "Asia/Kathmandu"),
    ("Itahari Sub-Metro", "Nepal", "Koshi", 26.6646, 87.2747, 110.0, 5.75, "Asia/Kathmandu"),
    ("Ghorahi Sub-Metro", "Nepal", "Lumbini", 28.0410, 82.4872, 701.0, 5.75, "Asia/Kathmandu"),
    ("Tulsipur Sub-Metro", "Nepal", "Lumbini", 28.1310, 82.2973, 685.0, 5.75, "Asia/Kathmandu"),
    ("Birendranagar Municipality", "Nepal", "Karnali", 28.6019, 81.6339, 665.0, 5.75, "Asia/Kathmandu"),
    ("Siddharthanagar (Bhairahawa)", "Nepal", "Lumbini", 27.5065, 83.4377, 108.0, 5.75, "Asia/Kathmandu"),
    ("Lumbini Sanskritik", "Nepal", "Lumbini", 27.4698, 83.2757, 150.0, 5.75, "Asia/Kathmandu"),
    ("Tansen Municipality (Palpa)", "Nepal", "Lumbini", 27.8673, 83.5467, 1372.0, 5.75, "Asia/Kathmandu"),
    ("Gorkha Municipality", "Nepal", "Gandaki", 28.0000, 84.6333, 1135.0, 5.75, "Asia/Kathmandu"),
    ("Ilam Municipality", "Nepal", "Koshi", 26.9094, 87.9282, 1208.0, 5.75, "Asia/Kathmandu"),
    ("Dhankuta Municipality", "Nepal", "Koshi", 26.9833, 87.3333, 1150.0, 5.75, "Asia/Kathmandu"),
    ("Banepa Municipality", "Nepal", "Bagmati", 27.6298, 85.5214, 1475.0, 5.75, "Asia/Kathmandu"),
    ("Panauti Municipality", "Nepal", "Bagmati", 27.5847, 85.5211, 1400.0, 5.75, "Asia/Kathmandu"),
    ("Kirtipur Municipality", "Nepal", "Bagmati", 27.6789, 85.2775, 1380.0, 5.75, "Asia/Kathmandu"),
    ("Damak Municipality", "Nepal", "Koshi", 26.6667, 87.7000, 124.0, 5.75, "Asia/Kathmandu"),
    ("Bhadrapur Municipality", "Nepal", "Koshi", 26.5440, 88.0943, 91.0, 5.75, "Asia/Kathmandu"),
    ("Jumla (Chandannath)", "Nepal", "Karnali", 29.2747, 82.1838, 2514.0, 5.75, "Asia/Kathmandu"),
    ("Jomsom (Gharapjhong)", "Nepal", "Gandaki", 28.7800, 83.7233, 2743.0, 5.75, "Asia/Kathmandu"),
    ("Namche (Khumbu Pasanglhamu)", "Nepal", "Koshi", 27.8069, 86.7140, 3440.0, 5.75, "Asia/Kathmandu"),
    ("Mahendranagar (Bhimdatta)", "Nepal", "Sudurpashchim", 28.9630, 80.1770, 229.0, 5.75, "Asia/Kathmandu"),
    ("Tikapur Municipality", "Nepal", "Sudurpashchim", 28.5282, 81.1245, 160.0, 5.75, "Asia/Kathmandu"),
    ("Baglung Municipality", "Nepal", "Gandaki", 28.2667, 83.6000, 1020.0, 5.75, "Asia/Kathmandu"),
    ("Kusma Municipality", "Nepal", "Gandaki", 28.2167, 83.6833, 898.0, 5.75, "Asia/Kathmandu"),
    ("Besisahar Municipality", "Nepal", "Gandaki", 28.2333, 84.3833, 760.0, 5.75, "Asia/Kathmandu"),
    ("Bidur Municipality", "Nepal", "Bagmati", 27.9167, 85.1500, 560.0, 5.75, "Asia/Kathmandu"),
    ("Charikot (Bhimeshwor)", "Nepal", "Bagmati", 27.6667, 86.0500, 1980.0, 5.75, "Asia/Kathmandu"),
    ("Taplejung (Phungling)", "Nepal", "Koshi", 27.3500, 87.6667, 1790.0, 5.75, "Asia/Kathmandu"),
    ("Phidim (Panchthar)", "Nepal", "Koshi", 27.1436, 87.7658, 1180.0, 5.75, "Asia/Kathmandu"),
    ("Bhojpur Municipality", "Nepal", "Koshi", 27.1714, 87.0503, 1540.0, 5.75, "Asia/Kathmandu"),
    ("Khandbari (Sankhuwasabha)", "Nepal", "Koshi", 27.3753, 87.2067, 1060.0, 5.75, "Asia/Kathmandu"),
    ("Diktel (Khotang)", "Nepal", "Koshi", 27.2117, 86.7928, 1650.0, 5.75, "Asia/Kathmandu"),
    ("Salleri (Solukhumbu)", "Nepal", "Koshi", 27.5050, 86.5872, 2390.0, 5.75, "Asia/Kathmandu"),
    ("Okhaldhunga (Siddhicharan)", "Nepal", "Koshi", 27.3167, 86.5000, 1720.0, 5.75, "Asia/Kathmandu"),
    ("Gaighat (Udayapur)", "Nepal", "Koshi", 26.7917, 86.7000, 150.0, 5.75, "Asia/Kathmandu"),
    ("Rajbiraj (Saptari)", "Nepal", "Madhesh", 26.5400, 86.7450, 75.0, 5.75, "Asia/Kathmandu"),
    ("Lahan (Siraha)", "Nepal", "Madhesh", 26.7167, 86.4833, 110.0, 5.75, "Asia/Kathmandu"),
    ("Jaleshwor (Mahottari)", "Nepal", "Madhesh", 26.6472, 85.8000, 62.0, 5.75, "Asia/Kathmandu"),
    ("Malangwa (Sarlahi)", "Nepal", "Madhesh", 26.8567, 85.5600, 78.0, 5.75, "Asia/Kathmandu"),
    ("Gaur (Rautahat)", "Nepal", "Madhesh", 26.7644, 85.2783, 66.0, 5.75, "Asia/Kathmandu"),
    ("Kalaiya (Bara)", "Nepal", "Madhesh", 27.0333, 85.0000, 85.0, 5.75, "Asia/Kathmandu"),
    ("Sindhulimadhi (Kamalamai)", "Nepal", "Bagmati", 27.2167, 85.9167, 450.0, 5.75, "Asia/Kathmandu"),
    ("Manthali (Ramechhap)", "Nepal", "Bagmati", 27.3944, 86.0600, 490.0, 5.75, "Asia/Kathmandu"),
    ("Dhunche (Rasuwa)", "Nepal", "Bagmati", 28.1117, 85.2967, 1960.0, 5.75, "Asia/Kathmandu"),
    ("Chautara (Sindhupalchok)", "Nepal", "Bagmati", 27.7725, 85.7069, 1410.0, 5.75, "Asia/Kathmandu"),
    ("Damauli (Vyas)", "Nepal", "Gandaki", 27.9772, 84.2667, 360.0, 5.75, "Asia/Kathmandu"),
    ("Putalibazar (Syangja)", "Nepal", "Gandaki", 28.0967, 83.8667, 850.0, 5.75, "Asia/Kathmandu"),
    ("Chame (Manang)", "Nepal", "Gandaki", 28.5528, 84.2367, 2670.0, 5.75, "Asia/Kathmandu"),
    ("Beni (Myagdi)", "Nepal", "Gandaki", 28.3444, 83.5681, 870.0, 5.75, "Asia/Kathmandu"),
    ("Kawasoti (Nawalpur)", "Nepal", "Gandaki", 27.6486, 84.1228, 170.0, 5.75, "Asia/Kathmandu"),
    ("Tamghas (Gulmi)", "Nepal", "Lumbini", 28.0667, 83.2500, 1520.0, 5.75, "Asia/Kathmandu"),
    ("Sandhikharka (Arghakhanchi)", "Nepal", "Lumbini", 27.9736, 83.1333, 980.0, 5.75, "Asia/Kathmandu"),
    ("Taulihawa (Kapilvastu)", "Nepal", "Lumbini", 27.5417, 83.0500, 105.0, 5.75, "Asia/Kathmandu"),
    ("Pyuthan (Khalanga)", "Nepal", "Lumbini", 28.0950, 82.8667, 1320.0, 5.75, "Asia/Kathmandu"),
    ("Liwang (Rolpa)", "Nepal", "Lumbini", 28.3017, 82.6333, 1370.0, 5.75, "Asia/Kathmandu"),
    ("Gulariya (Bardiya)", "Nepal", "Lumbini", 28.2083, 81.3444, 145.0, 5.75, "Asia/Kathmandu"),
    ("Musikot (Rukum West)", "Nepal", "Karnali", 28.6250, 82.4639, 1350.0, 5.75, "Asia/Kathmandu"),
    ("Salyan (Sharada)", "Nepal", "Karnali", 28.3750, 82.1639, 1520.0, 5.75, "Asia/Kathmandu"),
    ("Dailekh (Narayan)", "Nepal", "Karnali", 28.8444, 81.7167, 1440.0, 5.75, "Asia/Kathmandu"),
    ("Manma (Kalikot)", "Nepal", "Karnali", 29.1517, 81.6167, 1680.0, 5.75, "Asia/Kathmandu"),
    ("Dunai (Dolpa)", "Nepal", "Karnali", 28.9517, 82.8933, 2140.0, 5.75, "Asia/Kathmandu"),
    ("Simikot (Humla)", "Nepal", "Karnali", 29.9700, 81.8250, 2910.0, 5.75, "Asia/Kathmandu"),
    ("Gamgadhi (Mugu)", "Nepal", "Karnali", 29.5489, 82.1489, 2040.0, 5.75, "Asia/Kathmandu"),
    ("Dipayal Silgadhi (Doti)", "Nepal", "Sudurpashchim", 29.2611, 80.9389, 610.0, 5.75, "Asia/Kathmandu"),
    ("Amargadhi (Dadeldhura)", "Nepal", "Sudurpashchim", 29.2986, 80.5875, 1840.0, 5.75, "Asia/Kathmandu"),
    ("Dasharathchand (Baitadi)", "Nepal", "Sudurpashchim", 29.5536, 80.4167, 1560.0, 5.75, "Asia/Kathmandu"),
    ("Darchula (Mahakali)", "Nepal", "Sudurpashchim", 29.8458, 80.5500, 910.0, 5.75, "Asia/Kathmandu"),
    ("Chainpur (Bajhang)", "Nepal", "Sudurpashchim", 29.5500, 81.1833, 1340.0, 5.75, "Asia/Kathmandu"),
    ("Martadi (Bajura)", "Nepal", "Sudurpashchim", 29.4583, 81.4750, 1580.0, 5.75, "Asia/Kathmandu"),
    ("Mangalsen (Achham)", "Nepal", "Sudurpashchim", 29.1417, 81.2500, 1380.0, 5.75, "Asia/Kathmandu"),
    # Global Hindu / Nepali Diaspora Cities
    ("Varanasi (Kashi)", "India", "UP", 25.3176, 82.9739, 81.0, 5.50, "Asia/Kolkata"),
    ("New Delhi", "India", "Delhi", 28.6139, 77.2090, 216.0, 5.50, "Asia/Kolkata"),
    ("Ujjain", "India", "MP", 23.1765, 75.7885, 494.0, 5.50, "Asia/Kolkata"),
    ("Mumbai", "India", "MH", 19.0760, 72.8777, 14.0, 5.50, "Asia/Kolkata"),
    ("Bengaluru", "India", "KA", 12.9716, 77.5946, 920.0, 5.50, "Asia/Kolkata"),
    ("Berlin", "Germany", "BE", 52.5200, 13.4050, 34.0, 1.00, "Europe/Berlin"),
    ("Munich", "Germany", "BY", 48.1351, 11.5820, 519.0, 1.00, "Europe/Berlin"),
    ("London", "UK", "ENG", 51.5072, -0.1276, 11.0, 0.00, "Europe/London"),
    ("New York", "USA", "NY", 40.7128, -74.0060, 10.0, -5.00, "America/New_York"),
    ("San Francisco", "USA", "CA", 37.7749, -122.4194, 16.0, -8.00, "America/Los_Angeles"),
    ("Toronto", "Canada", "ON", 43.6532, -79.3832, 76.0, -5.00, "America/Toronto"),
    ("Sydney", "Australia", "NSW", -33.8688, 151.2093, 19.0, 10.00, "Australia/Sydney"),
    ("Tokyo", "Japan", "TYO", 35.6762, 139.6503, 40.0, 9.00, "Asia/Tokyo"),
    ("Dubai", "UAE", "DXB", 25.2048, 55.2708, 5.0, 4.00, "Asia/Dubai"),
]


def main() -> None:
    DB_PATH.parent.mkdir(parents=True, exist_ok=True)
    if DB_PATH.exists():
        DB_PATH.unlink()
    conn = sqlite3.connect(DB_PATH)
    cur = conn.cursor()
    cur.execute(
        """
        CREATE TABLE cities (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            country TEXT NOT NULL,
            region TEXT NOT NULL,
            lat REAL NOT NULL,
            lon REAL NOT NULL,
            elev REAL NOT NULL,
            tz_offset REAL NOT NULL,
            tz_id TEXT NOT NULL
        )
        """
    )
    cur.execute("CREATE INDEX idx_cities_name ON cities(name)")
    cur.executemany(
        "INSERT INTO cities(name, country, region, lat, lon, elev, tz_offset, tz_id) VALUES (?,?,?,?,?,?,?,?)",
        CITIES,
    )
    conn.commit()
    conn.close()
    print(f"Created {DB_PATH} with {len(CITIES)} locations.")


if __name__ == "__main__":
    main()
