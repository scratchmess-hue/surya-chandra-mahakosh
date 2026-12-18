#pragma once

#include "astro_types.hpp"

namespace mahakosh {

AshtakootaResult compute_ashtakoota_milan(
    const KundaliChart& boy,
    const KundaliChart& girl
);

// Shraddha Tithi (Aparahna Vyapini rule) for a given BS/Gregorian year
double find_shraddha_date_jd(
    int32_t greg_year,
    int32_t target_lunar_month_amanta,
    int32_t target_paksha,
    int32_t target_tithi,
    const ObserverLocation& loc
);

} // namespace mahakosh
