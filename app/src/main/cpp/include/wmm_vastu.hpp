#pragma once

#include "astro_types.hpp"

namespace mahakosh {

// Offline World Magnetic Model (WMM2025) geomagnetic declination & Vastu zone resolver
VastuMagneticResult compute_vastu_magnetic(
    double latitude_deg,
    double longitude_deg,
    double elevation_m,
    double decimal_year,
    double raw_magnetic_azimuth_deg
);

} // namespace mahakosh
