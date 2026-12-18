#include "cheena_cv_parser.hpp"
#include "ephemeris_engine.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace mahakosh {

namespace {
// Integral-image Sauvola adaptive binarization for uneven Lokta paper lighting
std::vector<uint8_t> sauvola_binarize(std::span<const uint8_t> gray, int32_t w, int32_t h) {
    std::vector<uint8_t> bin(static_cast<size_t>(w) * h, 255);
    if (w <= 0 || h <= 0 || gray.size() < static_cast<size_t>(w) * h) return bin;

    int32_t half = std::max(5, std::min(w, h) / 24);
    for (int32_t y = 0; y < h; ++y) {
        int32_t y0 = std::max(0, y - half), y1 = std::min(h - 1, y + half);
        for (int32_t x = 0; x < w; ++x) {
            int32_t x0 = std::max(0, x - half), x1 = std::min(w - 1, x + half);
            double sum = 0.0, sq = 0.0;
            int32_t cnt = 0;
            int32_t step = std::max(1, half / 3);
            for (int32_t yy = y0; yy <= y1; yy += step) {
                for (int32_t xx = x0; xx <= x1; xx += step) {
                    double v = gray[static_cast<size_t>(yy) * w + xx];
                    sum += v; sq += v * v; ++cnt;
                }
            }
            double mean = sum / std::max(1, cnt);
            double var = std::max(0.0, (sq / std::max(1, cnt)) - mean * mean);
            double sd = std::sqrt(var);
            double thresh = mean * (1.0 + 0.25 * ((sd / 128.0) - 1.0));
            uint8_t px = gray[static_cast<size_t>(y) * w + x];
            bin[static_cast<size_t>(y) * w + x] = (px < thresh) ? 0 : 255;
        }
    }
    return bin;
}

int32_t parse_int_token(const std::string& s, size_t pos) {
    int32_t val = 0;
    while (pos < s.size() && (s[pos] >= '0' && s[pos] <= '9')) {
        val = val * 10 + (s[pos] - '0');
        ++pos;
    }
    return val;
}
} // namespace

CheenaScanResult parse_cheena_grayscale(
    std::span<const uint8_t> gray_pixels,
    int32_t width,
    int32_t height,
    const std::string& ocr_hint_text
) {
    CheenaScanResult res;
    if (width < 16 || height < 16 || gray_pixels.size() < static_cast<size_t>(width) * height) {
        res.audit_notes = "Invalid or empty image buffer.";
        return res;
    }

    auto bin = sauvola_binarize(gray_pixels, width, height);

    // Detect diagonal/border line energy for Nepali Diamond Kundali grid
    int64_t ink_pixels = 0;
    int64_t diag_ink = 0;
    for (int32_t y = 0; y < height; ++y) {
        for (int32_t x = 0; x < width; ++x) {
            if (bin[static_cast<size_t>(y) * width + x] == 0) {
                ++ink_pixels;
                double nx = static_cast<double>(x) / width;
                double ny = static_cast<double>(y) / height;
                if (std::abs(nx - ny) < 0.04 || std::abs((1.0 - nx) - ny) < 0.04) {
                    ++diag_ink;
                }
            }
        }
    }

    double ink_ratio = static_cast<double>(ink_pixels) / (static_cast<double>(width) * height);
    res.grid_detected = (ink_ratio > 0.02 && diag_ink > 10);
    res.confidence = res.grid_detected ? std::min(0.95, 0.55 + ink_ratio * 2.0) : 0.25;

    // Parse OCR hint tokens (BS date e.g. "2081-01-15" or "BS:2058/04/12")
    for (size_t i = 0; i + 8 < ocr_hint_text.size(); ++i) {
        if (ocr_hint_text[i] >= '1' && ocr_hint_text[i] <= '2' &&
            ocr_hint_text[i + 4] == '-' && ocr_hint_text[i + 7] == '-') {
            int32_t y = parse_int_token(ocr_hint_text, i);
            int32_t m = parse_int_token(ocr_hint_text, i + 5);
            int32_t d = parse_int_token(ocr_hint_text, i + 8);
            if (y >= 1900 && y <= 2150 && m >= 1 && m <= 12 && d >= 1 && d <= 32) {
                res.detected_bs_year = y;
                res.detected_bs_month = m;
                res.detected_bs_day = d;
                break;
            }
        }
    }

    std::ostringstream oss;
    oss << "Sauvola adaptive binarization (" << width << "x" << height << "), ink="
        << static_cast<int>(ink_ratio * 100.0) << "%, diamond_diag=" << diag_ink;
    res.audit_notes = oss.str();
    return res;
}

std::vector<InverseSearchCandidate> inverse_ephemeris_search(
    int32_t start_year,
    int32_t end_year,
    const std::array<int32_t, 9>& target_rashis,
    int32_t target_lagna_rashi,
    const ObserverLocation& loc
) {
    std::vector<InverseSearchCandidate> candidates;
    if (end_year < start_year || (end_year - start_year) > 120) return candidates;

    double jd_start = gregorian_to_jd(start_year, 1, 1, 12.0);
    double jd_end = gregorian_to_jd(end_year, 12, 31, 12.0);

    // Coarse 3-day step for slow planets (Saturn, Jupiter, Rahu, Sun), then refine Moon & Lagna
    for (double jd = jd_start; jd <= jd_end; jd += 3.0) {
        int32_t slow_match = 0;
        int32_t slow_req = 0;
        for (int p : {0, 4, 6, 7}) {
            if (target_rashis[p] >= 0) {
                ++slow_req;
                auto pos = compute_planet(static_cast<PlanetId>(p), jd);
                if (pos.rashi == target_rashis[p]) ++slow_match;
            }
        }
        if (slow_match == slow_req) {
            // Refine day-by-day for Moon
            for (int d = -1; d <= 2; ++d) {
                double jd_d = jd + d;
                int32_t all_match = slow_match;
                int32_t all_req = slow_req;
                for (int p : {1, 2, 3, 5}) {
                    if (target_rashis[p] >= 0) {
                        ++all_req;
                        if (compute_planet(static_cast<PlanetId>(p), jd_d).rashi == target_rashis[p]) ++all_match;
                    }
                }
                if (all_match == all_req) {
                    // Find hour matching Lagna
                    double best_ut = 12.0;
                    if (target_lagna_rashi >= 0) {
                        for (int h = 0; h < 24; ++h) {
                            double jd_h = std::floor(jd_d - 0.5) + 0.5 + h / 24.0;
                            double lag = compute_lagna_sidereal(jd_h, loc);
                            int32_t lr = static_cast<int32_t>(std::floor(lag / 30.0)) % 12;
                            if (lr == target_lagna_rashi) {
                                best_ut = h;
                                ++all_match;
                                break;
                            }
                        }
                    }
                    int32_t gy, gm, gd;
                    double uh;
                    jd_to_gregorian(std::floor(jd_d - 0.5) + 0.5 + best_ut / 24.0, gy, gm, gd, uh);
                    candidates.push_back({gy, gm, gd, uh, all_match});
                    if (candidates.size() >= 10) return candidates;
                }
            }
        }
    }
    return candidates;
}

} // namespace mahakosh
