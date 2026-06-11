#include "PathfinderProcessor.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <unordered_set>

// ----------------------------------------------------------------
// Helpers: convert GrayImage mask → RgbImage for display
// ----------------------------------------------------------------
static RgbImage maskToRgb(const GrayImage& mask)
{
    RgbImage out(mask.h, mask.w);
    for (int y = 0; y < mask.h; ++y)
    for (int x = 0; x < mask.w; ++x) {
        uint8_t v = mask.get(y, x);
        out.get(y, x, 0) = v;
        out.get(y, x, 1) = v;
        out.get(y, x, 2) = v;
    }
    return out;
}

// ----------------------------------------------------------------
// Simple pixel-draw helpers (no external graphics lib)
// ----------------------------------------------------------------
static void drawPixelSafe(RgbImage& img, int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
    if (x < 0 || x >= img.w || y < 0 || y >= img.h) return;
    img.get(y, x, 0) = r;
    img.get(y, x, 1) = g;
    img.get(y, x, 2) = b;
}

static void drawThickLine(RgbImage& img,
                           int x0, int y0, int x1, int y1,
                           uint8_t r, uint8_t g, uint8_t b, int thickness = 3)
{
    // Bresenham + thickness
    int dx = std::abs(x1 - x0), dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1, sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    int half = thickness / 2;

    int cx = x0, cy = y0;
    while (true) {
        for (int oy = -half; oy <= half; ++oy)
        for (int ox = -half; ox <= half; ++ox)
            drawPixelSafe(img, cx + ox, cy + oy, r, g, b);
        if (cx == x1 && cy == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; cx += sx; }
        if (e2 <  dx) { err += dx; cy += sy; }
    }
}

static void drawRect(RgbImage& img, const Rect& bbox,
                     uint8_t r, uint8_t g, uint8_t b, int thickness = 2)
{
    for (int t = 0; t < thickness; ++t) {
        for (int x = bbox.left; x <= bbox.right; ++x) {
            drawPixelSafe(img, x, bbox.top  + t, r, g, b);
            drawPixelSafe(img, x, bbox.bottom-t, r, g, b);
        }
        for (int y = bbox.top; y <= bbox.bottom; ++y) {
            drawPixelSafe(img, bbox.left  + t, y, r, g, b);
            drawPixelSafe(img, bbox.right - t, y, r, g, b);
        }
    }
}

static void fillCircle(RgbImage& img, int cx, int cy, int radius,
                        uint8_t r, uint8_t g, uint8_t b)
{
    for (int dy = -radius; dy <= radius; ++dy)
    for (int dx = -radius; dx <= radius; ++dx)
        if (dx*dx + dy*dy <= radius*radius)
            drawPixelSafe(img, cx + dx, cy + dy, r, g, b);
}

// ----------------------------------------------------------------
// Ray-hits-box check (mirrors C# RayHitsBox)
// ----------------------------------------------------------------
static bool rayHitsBox(const Rect& bbox, const ObjectInfo& cur, double proj)
{
    float corners[4][2] = {
        {(float)(bbox.left   - cur.cx), (float)(bbox.top    - cur.cy)},
        {(float)(bbox.right  - cur.cx), (float)(bbox.top    - cur.cy)},
        {(float)(bbox.right  - cur.cx), (float)(bbox.bottom - cur.cy)},
        {(float)(bbox.left   - cur.cx), (float)(bbox.bottom - cur.cy)},
    };
    float mn = 1e18f, mx = -1e18f;
    for (auto& c : corners) {
        float perp = (float)(c[0] * (-cur.dy) + c[1] * cur.dx);
        mn = std::min(mn, perp);
        mx = std::max(mx, perp);
    }
    double margin = 10.0 + proj * 0.02;
    return (mn - margin <= 0) && (0 <= mx + margin);
}

// ----------------------------------------------------------------
// Main processing
// ----------------------------------------------------------------
ProcessingResult processImage(const RgbImage& original)
{
    ProcessingResult result;

    // --- Step 1: Noise removal + colour correction ---
    auto img = CustomCv::mediaFilter(original, 5);
    img       = CustomCv::mediaFilter(img, 5);
    img       = CustomCv::robustAutolevels(img, 5);
    result.steps.push_back({img, "Шаг 1: Удаление шума и цветокоррекция"});

    int h = img.h, w = img.w;

    GrayImage redMask(h, w), yellowDots(h, w), gray(h, w);
    std::vector<int> maxRgb(h * w), minRgb(h * w), colorDiff(h * w);

    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
        int r = img.get(y, x, 0), g2 = img.get(y, x, 1), b = img.get(y, x, 2);
        if (r > 150 && g2 < 100 && b < 100) redMask.get(y, x) = 255;
        if (r > 150 && g2 > 150 && b < 100) yellowDots.get(y, x) = 255;
        if (yellowDots.get(y, x) > redMask.get(y, x)) redMask.get(y, x) = yellowDots.get(y, x);
        gray.get(y, x) = (uint8_t)std::clamp((int)(0.299*r + 0.587*g2 + 0.114*b), 0, 255);
        int mx = std::max({r, g2, b}), mn = std::min({r, g2, b});
        maxRgb[y*w + x] = mx;
        minRgb[y*w + x] = mn;
        colorDiff[y*w + x] = mx - mn;
    }

    redMask = CustomCv::closing(redMask, 7);
    redMask = CustomCv::fillHolesByLargestBackground(redMask);
    result.steps.push_back({maskToRgb(redMask), "Шаг 2: Поиск красной стартовой стрелки"});

    // --- Step 3: White mask (regular arrows) ---
    double threshold = CustomCv::kmeansThreshold(gray);
    GrayImage whiteMask(h, w), greenDots(h, w);
    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
        int r = img.get(y, x, 0), g2 = img.get(y, x, 1), b = img.get(y, x, 2);
        if (gray.get(y, x) > threshold && colorDiff[y*w + x] < 40) whiteMask.get(y, x) = 255;
        if (g2 > 100 && g2 > r + 30 && g2 > b + 30) greenDots.get(y, x) = 255;
    }

    auto expandedWhiteForDots = CustomCv::dilate(whiteMask, 15);
    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
        if (greenDots.get(y, x) > 0 && expandedWhiteForDots.get(y, x) > 0)
            whiteMask.get(y, x) = 255;

    whiteMask = CustomCv::closing(whiteMask, 9);
    whiteMask = CustomCv::fillHolesByLargestBackground(whiteMask);
    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
        if (redMask.get(y, x) > 0) whiteMask.get(y, x) = 0;
    result.steps.push_back({maskToRgb(whiteMask), "Шаг 3: Поиск обычных стрелок"});

    // --- Step 4: Treasure mask ---
    auto redLabels   = CustomCv::connectedComponents(redMask);
    auto whiteLabels = CustomCv::connectedComponents(whiteMask);

    ObjectInfo startArrow;
    bool foundStart = false;
    int startArrowLabelId = 0;
    for (auto& [lid, cnt] : CustomCv::labelCounts(redLabels)) {
        if (lid == 0 || cnt <= 100) continue;
        auto props = CustomCv::getObjectProperties(redLabels, lid);
        if (props) { startArrow = *props; startArrowLabelId = lid; foundStart = true; break; }
    }
    if (!foundStart) throw std::runtime_error("Красная стартовая стрелка не найдена.");

    GrayImage treasureMask(h, w);
    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
        if (maxRgb[y*w + x] > 50 && colorDiff[y*w + x] >= 40) treasureMask.get(y, x) = 255;

    auto startArrowMask  = CustomCv::maskFromLabel(redLabels, startArrowLabelId);
    auto expandedStart   = CustomCv::dilate(startArrowMask, 5);
    auto expandedWhite   = CustomCv::dilate(whiteMask, 5);
    GrayImage potTreasures = treasureMask;
    for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
        if (expandedStart.get(y, x) > 0 || expandedWhite.get(y, x) > 0)
            potTreasures.get(y, x) = 0;

    potTreasures = CustomCv::closing(potTreasures, 5);
    result.steps.push_back({maskToRgb(potTreasures), "Шаг 4: Поиск потенциальных кладов"});

    // --- Step 5: Classify objects ---
    auto treasureLabels = CustomCv::connectedComponents(potTreasures);
    std::vector<ObjectInfo> arrows, treasures;

    for (auto& [lid, cnt] : CustomCv::labelCounts(whiteLabels)) {
        if (lid == 0 || cnt <= 150 || cnt > 100000) continue;
        auto props = CustomCv::getObjectProperties(whiteLabels, lid);
        if (!props) continue;
        if (props->elongation < 2.5) { props->type = "treasure"; treasures.push_back(*props); }
        else                          { props->type = "arrow";    arrows.push_back(*props); }
    }
    for (auto& [lid, cnt] : CustomCv::labelCounts(treasureLabels)) {
        if (lid == 0 || cnt <= 150 || cnt > 100000) continue;
        auto props = CustomCv::getObjectProperties(treasureLabels, lid);
        if (!props) continue;
        if (props->elongation > 2.5) { props->type = "arrow";    arrows.push_back(*props); }
        else                          { props->type = "treasure"; treasures.push_back(*props); }
    }

    // Draw debug step
    RgbImage debug = original;
    for (auto& obj : arrows) {
        drawRect(debug, obj.bbox, 0, 0, 255, 2);            // blue rect
        drawThickLine(debug,
            (int)obj.cx, (int)obj.cy,
            (int)(obj.cx + obj.dx * 40), (int)(obj.cy + obj.dy * 40),
            0, 255, 255, 4);                                // cyan line
        fillCircle(debug, (int)obj.cx, (int)obj.cy, 3, 0, 255, 255);
    }
    for (auto& obj : treasures) {
        drawRect(debug, obj.bbox, 255, 0, 255, 2);          // magenta rect
        fillCircle(debug, (int)obj.cx, (int)obj.cy, 3, 255, 0, 255);
    }
    drawRect(debug, startArrow.bbox, 255, 0, 0, 2);
    drawThickLine(debug,
        (int)startArrow.cx, (int)startArrow.cy,
        (int)(startArrow.cx + startArrow.dx * 40), (int)(startArrow.cy + startArrow.dy * 40),
        255, 255, 0, 4);
    fillCircle(debug, (int)startArrow.cx, (int)startArrow.cy, 3, 255, 255, 0);
    result.steps.push_back({debug, "Шаг 5: Распознанные объекты и направления"});

    // --- Assign IDs ---
    for (int i = 0; i < (int)arrows.size();   ++i) arrows[i].id   = "arrow_"   + std::to_string(i);
    for (int i = 0; i < (int)treasures.size(); ++i) treasures[i].id = "treasure_" + std::to_string(i);
    startArrow.id = "start";

    std::vector<ObjectInfo> allTargets;
    allTargets.insert(allTargets.end(), arrows.begin(),    arrows.end());
    allTargets.insert(allTargets.end(), treasures.begin(), treasures.end());

    // --- DFS pathfinding ---
    struct Pt { float x, y; };
    std::unordered_set<std::string> failedNodes;

    struct DfsResult { std::vector<Pt> path; const ObjectInfo* treasure = nullptr; };

    std::function<DfsResult(std::vector<Pt>, const ObjectInfo&, std::unordered_set<std::string>)> dfs;
    dfs = [&](std::vector<Pt> curPath, const ObjectInfo& cur, std::unordered_set<std::string> visited) -> DfsResult {
        if (cur.type == "treasure") return {curPath, &cur};
        if (failedNodes.count(cur.id)) return {};

        // candidates: objects in front of this arrow
        std::vector<std::pair<double, const ObjectInfo*>> candidates;
        for (auto& obj : allTargets) {
            if (visited.count(obj.id)) continue;
            double vx = obj.cx - cur.cx, vy = obj.cy - cur.cy;
            double proj = vx * cur.dx + vy * cur.dy;
            if (proj <= 10) continue;
            if (rayHitsBox(obj.bbox, cur, proj))
                candidates.push_back({proj, &obj});
        }
        std::sort(candidates.begin(), candidates.end(), [](auto& a, auto& b){ return a.first < b.first; });

        for (auto& [proj, nextObj] : candidates) {
            visited.insert(nextObj->id);
            auto newPath = curPath;
            newPath.push_back({(float)nextObj->cx, (float)nextObj->cy});
            // We need to pass a copy of the object (not a pointer to local) — store by value
            auto sub = dfs(newPath, *nextObj, visited);
            if (!sub.path.empty()) {
                // fix up treasure pointer: find the last item
                return sub;
            }
            visited.erase(nextObj->id);
        }
        failedNodes.insert(cur.id);
        return {};
    };

    auto dfsRes = dfs({{(float)startArrow.cx, (float)startArrow.cy}}, startArrow, {startArrow.id});
    std::vector<Pt> path;
    const ObjectInfo* treasureFound = nullptr;

    if (!dfsRes.path.empty()) {
        path = dfsRes.path;
        treasureFound = dfsRes.treasure;
    } else {
        // Greedy fallback
        path = {{(float)startArrow.cx, (float)startArrow.cy}};
        const ObjectInfo* curr = &startArrow;
        std::unordered_set<std::string> visited = {startArrow.id};
        while (true) {
            const ObjectInfo* best = nullptr;
            double bestProj = 1e18;
            for (auto& obj : allTargets) {
                if (visited.count(obj.id)) continue;
                double vx = obj.cx - curr->cx, vy = obj.cy - curr->cy;
                double proj = vx * curr->dx + vy * curr->dy;
                if (proj > 10 && rayHitsBox(obj.bbox, *curr, proj) && proj < bestProj) {
                    bestProj = proj; best = &obj;
                }
            }
            if (!best) break;
            path.push_back({(float)best->cx, (float)best->cy});
            curr = best;
            visited.insert(best->id);
            if (best->type == "treasure") { treasureFound = best; break; }
        }
    }

    // --- Draw final result ---
    RgbImage finalImage = original;
    for (int i = 0; i + 1 < (int)path.size(); ++i) {
        drawThickLine(finalImage,
            (int)path[i].x,   (int)path[i].y,
            (int)path[i+1].x, (int)path[i+1].y,
            0, 255, 0, 5);
        fillCircle(finalImage, (int)path[i].x, (int)path[i].y, 5, 255, 255, 0);
    }
    if (!path.empty())
        fillCircle(finalImage, (int)path.back().x, (int)path.back().y, 5, 255, 255, 0);

    if (treasureFound) {
        const auto& r = treasureFound->bbox;
        Rect bigger = {r.left - 10, r.top - 10, r.right + 10, r.bottom + 10};
        drawRect(finalImage, bigger, 255, 0, 255, 4);
        if (!path.empty())
            drawThickLine(finalImage,
                (int)path.back().x, (int)path.back().y,
                (int)treasureFound->cx, (int)treasureFound->cy,
                0, 255, 0, 5);
    }

    result.resultImage = finalImage;
    result.hasResult   = true;
    result.status      = treasureFound
        ? "Готово! Путь построен, клад найден."
        : "Готово, но клад не найден. Построен возможный путь.";
    return result;
}
