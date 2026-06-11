#include "CustomCv.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <numeric>
#include <unordered_map>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace CustomCv {

// ----------------------------------------------------------------
// Median filter (per-channel)
// ----------------------------------------------------------------
RgbImage mediaFilter(const RgbImage& img, int kernelSize)
{
    int h = img.h, w = img.w, pad = kernelSize / 2;
    RgbImage out(h, w);
    std::vector<uint8_t> vals(kernelSize * kernelSize);

    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
    for (int c = 0; c < 3; ++c) {
        int k = 0;
        for (int dy = -pad; dy <= pad; ++dy)
        for (int dx = -pad; dx <= pad; ++dx) {
            int yy = std::clamp(y + dy, 0, h - 1);
            int xx = std::clamp(x + dx, 0, w - 1);
            vals[k++] = img.get(yy, xx, c);
        }
        std::sort(vals.begin(), vals.end());
        out.get(y, x, c) = vals[vals.size() / 2];
    }
    return out;
}

// ----------------------------------------------------------------
// Robust autolevels
// ----------------------------------------------------------------
RgbImage robustAutolevels(const RgbImage& img, int percent)
{
    int h = img.h, w = img.w;
    RgbImage out(h, w);
    std::vector<uint8_t> ch(h * w);

    for (int c = 0; c < 3; ++c) {
        for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            ch[y * w + x] = img.get(y, x, c);

        std::sort(ch.begin(), ch.end());
        int n = (int)ch.size();
        int minIdx = std::clamp((int)std::round(percent / 100.0 * (n - 1)), 0, n - 1);
        int maxIdx = std::clamp((int)std::round((100 - percent) / 100.0 * (n - 1)), 0, n - 1);
        double cMin = ch[minIdx], cMax = ch[maxIdx];

        for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            if (cMax <= cMin) {
                out.get(y, x, c) = img.get(y, x, c);
            } else {
                double s = (img.get(y, x, c) - cMin) * 255.0 / (cMax - cMin);
                out.get(y, x, c) = (uint8_t)std::clamp((int)std::round(s), 0, 255);
            }
        }
    }
    return out;
}

// ----------------------------------------------------------------
// Grayscale
// ----------------------------------------------------------------
GrayImage toGray(const RgbImage& img)
{
    GrayImage out(img.h, img.w);
    for (int y = 0; y < img.h; ++y)
    for (int x = 0; x < img.w; ++x)
        out.get(y, x) = (uint8_t)std::clamp(
            (int)(0.299 * img.get(y, x, 0) + 0.587 * img.get(y, x, 1) + 0.114 * img.get(y, x, 2)),
            0, 255);
    return out;
}

// ----------------------------------------------------------------
// K-means threshold (2-class)
// ----------------------------------------------------------------
double kmeansThreshold(const GrayImage& gray)
{
    uint8_t mn = 255, mx = 0;
    for (int y = 0; y < gray.h; ++y)
    for (int x = 0; x < gray.w; ++x) {
        mn = std::min(mn, gray.get(y, x));
        mx = std::max(mx, gray.get(y, x));
    }
    double c1 = mn, c2 = mx;
    for (int iter = 0; iter < 100; ++iter) {
        double s1 = 0, s2 = 0; int n1 = 0, n2 = 0;
        for (int y = 0; y < gray.h; ++y)
        for (int x = 0; x < gray.w; ++x) {
            double v = gray.get(y, x);
            if (std::abs(v - c1) <= std::abs(v - c2)) { s1 += v; ++n1; }
            else { s2 += v; ++n2; }
        }
        double nc1 = n1 > 0 ? s1 / n1 : c1;
        double nc2 = n2 > 0 ? s2 / n2 : c2;
        if (std::abs(c1 - nc1) < 1 && std::abs(c2 - nc2) < 1) break;
        c1 = nc1; c2 = nc2;
    }
    return (c1 + c2) / 2.0;
}

// ----------------------------------------------------------------
// Morphology helpers
// ----------------------------------------------------------------
GrayImage dilate(const GrayImage& bin, int kernelSize)
{
    int h = bin.h, w = bin.w, pad = kernelSize / 2;
    GrayImage out(h, w);
    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
        uint8_t mx = 0;
        for (int dy = -pad; dy <= pad; ++dy)
        for (int dx = -pad; dx <= pad; ++dx) {
            int yy = y + dy, xx = x + dx;
            if (yy >= 0 && yy < h && xx >= 0 && xx < w)
                mx = std::max(mx, bin.get(yy, xx));
        }
        out.get(y, x) = mx;
    }
    return out;
}

GrayImage erode(const GrayImage& bin, int kernelSize)
{
    int h = bin.h, w = bin.w, pad = kernelSize / 2;
    GrayImage out(h, w);
    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
        uint8_t mn = 255;
        for (int dy = -pad; dy <= pad; ++dy)
        for (int dx = -pad; dx <= pad; ++dx) {
            int yy = y + dy, xx = x + dx;
            uint8_t v = (yy >= 0 && yy < h && xx >= 0 && xx < w) ? bin.get(yy, xx) : 255;
            mn = std::min(mn, v);
        }
        out.get(y, x) = mn;
    }
    return out;
}

GrayImage closing(const GrayImage& bin, int kernelSize) { return erode(dilate(bin, kernelSize), kernelSize); }
GrayImage opening(const GrayImage& bin, int kernelSize) { return dilate(erode(bin, kernelSize), kernelSize); }

// ----------------------------------------------------------------
// Connected components (union-find, 4-connectivity)
// ----------------------------------------------------------------
IntImage connectedComponents(const GrayImage& binary)
{
    int h = binary.h, w = binary.w;
    IntImage labels(h, w, 0);
    std::unordered_map<int,int> parent;
    int nextLabel = 1;

    std::function<int(int)> find = [&](int i) -> int {
        int root = i;
        while (parent[root] != root) root = parent[root];
        while (i != root) { int nxt = parent[i]; parent[i] = root; i = nxt; }
        return root;
    };
    auto unite = [&](int a, int b) {
        int ra = find(a), rb = find(b);
        if (ra == rb) return;
        if (ra < rb) parent[rb] = ra; else parent[ra] = rb;
    };

    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
        if (binary.get(y, x) == 0) continue;
        int top  = y > 0 ? labels.get(y-1, x) : 0;
        int left = x > 0 ? labels.get(y, x-1) : 0;
        if (!top && !left) {
            labels.get(y, x) = nextLabel;
            parent[nextLabel] = nextLabel;
            ++nextLabel;
        } else if (top && !left) {
            labels.get(y, x) = top;
        } else if (!top && left) {
            labels.get(y, x) = left;
        } else {
            labels.get(y, x) = std::min(top, left);
            unite(top, left);
        }
    }
    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
        if (labels.get(y, x) > 0)
            labels.get(y, x) = find(labels.get(y, x));

    return labels;
}

// ----------------------------------------------------------------
// Label counts (sorted by label id)
// ----------------------------------------------------------------
std::vector<std::pair<int,int>> labelCounts(const IntImage& labels)
{
    std::map<int,int> counts;
    for (int y = 0; y < labels.h; ++y)
    for (int x = 0; x < labels.w; ++x)
        counts[labels.get(y, x)]++;
    return {counts.begin(), counts.end()};
}

// ----------------------------------------------------------------
// Fill holes by largest background
// ----------------------------------------------------------------
GrayImage fillHolesByLargestBackground(const GrayImage& mask)
{
    GrayImage inv(mask.h, mask.w);
    for (int y = 0; y < mask.h; ++y)
    for (int x = 0; x < mask.w; ++x)
        inv.get(y, x) = (uint8_t)(255 - mask.get(y, x));

    auto lbl    = connectedComponents(inv);
    auto counts = labelCounts(lbl);
    if (counts.size() <= 1) return mask;

    int bgLabel = 0;
    int bgCount = -1;
    for (auto& [id, cnt] : counts) {
        if (id == 0) continue;
        if (cnt > bgCount) { bgCount = cnt; bgLabel = id; }
    }

    GrayImage filled = mask;
    for (int y = 0; y < mask.h; ++y)
    for (int x = 0; x < mask.w; ++x)
        if (lbl.get(y, x) > 0 && lbl.get(y, x) != bgLabel)
            filled.get(y, x) = 255;
    return filled;
}

// ----------------------------------------------------------------
// Mask from label
// ----------------------------------------------------------------
GrayImage maskFromLabel(const IntImage& labels, int labelId)
{
    GrayImage out(labels.h, labels.w);
    for (int y = 0; y < labels.h; ++y)
    for (int x = 0; x < labels.w; ++x)
        if (labels.get(y, x) == labelId)
            out.get(y, x) = 255;
    return out;
}

// ----------------------------------------------------------------
// Object properties (moments + arrow direction)
// ----------------------------------------------------------------
std::optional<ObjectInfo> getObjectProperties(const IntImage& labels, int labelId)
{
    std::vector<int> xs, ys;
    int minX = labels.w, minY = labels.h, maxX = 0, maxY = 0;

    for (int y = 0; y < labels.h; ++y)
    for (int x = 0; x < labels.w; ++x) {
        if (labels.get(y, x) != labelId) continue;
        xs.push_back(x); ys.push_back(y);
        minX = std::min(minX, x); minY = std::min(minY, y);
        maxX = std::max(maxX, x); maxY = std::max(maxY, y);
    }
    int m00 = (int)xs.size();
    if (m00 == 0) return std::nullopt;

    double cx = std::accumulate(xs.begin(), xs.end(), 0.0) / m00;
    double cy = std::accumulate(ys.begin(), ys.end(), 0.0) / m00;

    double mu20 = 0, mu02 = 0, mu11 = 0;
    for (int i = 0; i < m00; ++i) {
        double dx = xs[i] - cx, dy = ys[i] - cy;
        mu20 += dx * dx; mu02 += dy * dy; mu11 += dx * dy;
    }

    double disc = std::sqrt(4 * mu11 * mu11 + (mu20 - mu02) * (mu20 - mu02));
    double lambda1 = (mu20 + mu02) / 2.0 + disc / 2.0;
    double lambda2 = (mu20 + mu02) / 2.0 - disc / 2.0;
    double elongation = lambda2 > 0 ? lambda1 / lambda2 : 100.0;

    double angle1 = 0.5 * std::atan2(2 * mu11, mu20 - mu02);
    double angle2 = angle1 + M_PI / 2.0;

    double bestDx = 0, bestDy = 0, maxAsymmetry = -1;
    for (double angle : {angle1, angle2}) {
        double dxLine = std::cos(angle), dyLine = std::sin(angle);
        double minM1 = 1e18, maxM1 = -1e18, minM2 = 1e18, maxM2 = -1e18;
        int mass1 = 0, mass2 = 0;
        for (int i = 0; i < m00; ++i) {
            double px = xs[i] - cx, py = ys[i] - cy;
            double projMajor = px * dxLine + py * dyLine;
            double projMinor = px * (-dyLine) + py * dxLine;
            if (projMajor > 0) {
                ++mass1;
                minM1 = std::min(minM1, projMinor);
                maxM1 = std::max(maxM1, projMinor);
            } else if (projMajor < 0) {
                ++mass2;
                minM2 = std::min(minM2, projMinor);
                maxM2 = std::max(maxM2, projMinor);
            }
        }
        double w1 = (mass1 > 0) ? (maxM1 - minM1) : 0;
        double w2 = (mass2 > 0) ? (maxM2 - minM2) : 0;
        double s1 = w1 * mass1, s2 = w2 * mass2;
        double asymmetry = std::abs(s1 - s2);
        if (asymmetry > maxAsymmetry) {
            maxAsymmetry = asymmetry;
            if (s1 > s2) { bestDx = dxLine;  bestDy = dyLine;  }
            else         { bestDx = -dxLine; bestDy = -dyLine; }
        }
    }

    ObjectInfo info;
    info.cx = cx; info.cy = cy;
    info.dx = bestDx; info.dy = bestDy;
    info.area = m00;
    info.elongation = elongation;
    info.bbox = {minX, minY, maxX, maxY};
    return info;
}

} // namespace CustomCv
