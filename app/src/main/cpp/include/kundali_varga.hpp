#pragma once

#include "astro_types.hpp"

namespace mahakosh {

// Divisional chart Rashi calculation for all 16 Shodashvarga charts:
// 0=D1, 1=D2, 2=D3, 3=D4, 4=D7, 5=D9, 6=D10, 7=D12,
// 8=D16, 9=D20, 10=D24, 11=D27, 12=D30, 13=D40, 14=D45, 15=D60
int32_t compute_varga_rashi(int32_t varga_idx, double sidereal_lon);

// Full Janma Kundali & Traditional Nepali Cheena generator
KundaliChart compute_kundali(
    double jd_ut,
    const ObserverLocation& loc,
    EphemerisMode mode = EphemerisMode::DRIK_GANITA,
    AyanamsaType ayanamsa = AyanamsaType::LAHIRI,
    HouseSystem house_sys = HouseSystem::WHOLE_SIGN
);

} // namespace mahakosh
