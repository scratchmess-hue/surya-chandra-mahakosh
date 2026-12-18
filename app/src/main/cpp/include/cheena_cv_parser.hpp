#pragma once

#include "astro_types.hpp"
#include <span>
#include <string>
#include <vector>

namespace mahakosh {

// Offline C++ image deskew, adaptive Sauvola binarization, diamond Kundali grid parser,
// and Inverse Ephemeris Search when only a chart grid is legible.
CheenaScanResult parse_cheena_grayscale(
    std::span<const uint8_t> gray_pixels,
    int32_t width,
    int32_t height,
    const std::string& ocr_hint_text
);

struct InverseSearchCandidate {
    int32_t greg_year;
    int32_t greg_month;
    int32_t greg_day;
    double ut_hours;
    int32_t matched_planets;
};

std::vector<InverseSearchCandidate> inverse_ephemeris_search(
    int32_t start_year,
    int32_t end_year,
    const std::array<int32_t, 9>& target_rashis, // -1 if unknown
    int32_t target_lagna_rashi,
    const ObserverLocation& loc
);

} // namespace mahakosh
