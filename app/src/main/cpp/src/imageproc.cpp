// Image processing for Cheena / Janmapatrika scans:
// integral-image Sauvola adaptive binarisation + projection/diagonal chart detector.
#include "core.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace mk {

ChartDetect processCheenaImage(std::vector<uint8_t>& gray, int w, int h) {
    ChartDetect res;
    if (w < 32 || h < 32 || static_cast<int>(gray.size()) < w * h) return res;

    // 1. Integral image + squared integral image for O(1) window mean & stddev
    const int stride = w + 1;
    std::vector<double> ii(static_cast<size_t>(stride) * (h + 1), 0.0);
    std::vector<double> ii2(static_cast<size_t>(stride) * (h + 1), 0.0);
    for (int y = 0; y < h; ++y) {
        double rowSum = 0.0, rowSq = 0.0;
        for (int x = 0; x < w; ++x) {
            double v = gray[static_cast<size_t>(y) * w + x];
            rowSum += v;
            rowSq += v * v;
            ii[static_cast<size_t>(y + 1) * stride + (x + 1)] = ii[static_cast<size_t>(y) * stride + (x + 1)] + rowSum;
            ii2[static_cast<size_t>(y + 1) * stride + (x + 1)] = ii2[static_cast<size_t>(y) * stride + (x + 1)] + rowSq;
        }
    }

    int rad = std::clamp(std::min(w, h) / 28, 6, 28);
    std::vector<uint8_t> bin(static_cast<size_t>(w) * h, 255);
    std::vector<int> rowInk(h, 0), colInk(w, 0);
    long totalInk = 0;

    for (int y = 0; y < h; ++y) {
        int y0 = std::max(0, y - rad), y1 = std::min(h - 1, y + rad);
        for (int x = 0; x < w; ++x) {
            int x0 = std::max(0, x - rad), x1 = std::min(w - 1, x + rad);
            double area = static_cast<double>((y1 - y0 + 1) * (x1 - x0 + 1));
            double sum = ii[(y1 + 1) * stride + (x1 + 1)] - ii[y0 * stride + (x1 + 1)]
                       - ii[(y1 + 1) * stride + x0] + ii[y0 * stride + x0];
            double sq  = ii2[(y1 + 1) * stride + (x1 + 1)] - ii2[y0 * stride + (x1 + 1)]
                       - ii2[(y1 + 1) * stride + x0] + ii2[y0 * stride + x0];
            double mean = sum / area;
            double var = std::max(0.0, (sq / area) - mean * mean);
            double thresh = mean * (1.0 + 0.22 * (std::sqrt(var) / 128.0 - 1.0));
            uint8_t px = gray[static_cast<size_t>(y) * w + x];
            if (px < thresh) {
                bin[static_cast<size_t>(y) * w + x] = 0;
                rowInk[y]++;
                colInk[x]++;
                totalInk++;
            }
        }
    }
    gray = std::move(bin);

    // 2. Locate bounding box of dense line structure
    int x0 = w, x1 = 0, y0 = h, y1 = 0;
    for (int y = 0; y < h; ++y) if (rowInk[y] > w / 25) { y0 = std::min(y0, y); y1 = std::max(y1, y); }
    for (int x = 0; x < w; ++x) if (colInk[x] > h / 25) { x0 = std::min(x0, x); x1 = std::max(x1, x); }
    if (x1 - x0 < w / 5 || y1 - y0 < h / 5) return res;

    // 3. Distinguish North-Indian Diamond (strong diagonals inside box) vs South-Indian Square
    int bw = x1 - x0 + 1, bh = y1 - y0 + 1;
    long diagHits = 0, diagSamples = 0;
    for (int i = 0; i < std::min(bw, bh); ++i) {
        int gx1 = x0 + (i * bw) / std::min(bw, bh);
        int gx2 = x1 - (i * bw) / std::min(bw, bh);
        int gy = y0 + (i * bh) / std::min(bw, bh);
        diagSamples += 2;
        for (int d = -2; d <= 2; ++d) {
            int cx1 = std::clamp(gx1 + d, 0, w - 1);
            int cx2 = std::clamp(gx2 + d, 0, w - 1);
            if (gray[static_cast<size_t>(gy) * w + cx1] == 0) { diagHits++; break; }
            if (gray[static_cast<size_t>(gy) * w + cx2] == 0) { diagHits++; break; }
        }
    }

    double diagRatio = static_cast<double>(diagHits) / std::max<long>(1, diagSamples);
    double inkFrac = static_cast<double>(totalInk) / (static_cast<double>(w) * h);
    res.found = (inkFrac > 0.015 && inkFrac < 0.65);
    res.type = (diagRatio > 0.25) ? 1 : 2;
    res.x0 = x0; res.y0 = y0; res.x1 = x1; res.y1 = y1;
    res.confidence = res.found ? std::min(0.96, 0.45 + diagRatio * 0.8 + inkFrac) : 0.15;
    return res;
}

} // namespace mk
