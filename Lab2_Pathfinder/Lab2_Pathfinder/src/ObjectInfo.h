#pragma once
#include <string>
#include <vector>

struct Rect {
    int left = 0, top = 0, right = 0, bottom = 0;
    int width()  const { return right - left; }
    int height() const { return bottom - top; }
};

struct ObjectInfo {
    std::string id;
    std::string type = "arrow"; // "arrow" | "treasure"
    double cx = 0, cy = 0;
    double dx = 0, dy = 0;
    int    area = 0;
    double elongation = 0;
    Rect   bbox;
};
