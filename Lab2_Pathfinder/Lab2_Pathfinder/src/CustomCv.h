#pragma once
#include <vector>
#include <cstdint>
#include <optional>
#include "ObjectInfo.h"

// ----------------------------------------------------------------
// Simple image containers
// ----------------------------------------------------------------
struct RgbImage {
    int h = 0, w = 0;
    std::vector<uint8_t> data; // data[y*w*3 + x*3 + c]

    RgbImage() = default;
    RgbImage(int h, int w) : h(h), w(w), data(h * w * 3, 0) {}

    uint8_t  get(int y, int x, int c) const { return data[(y*w + x)*3 + c]; }
    uint8_t& get(int y, int x, int c)       { return data[(y*w + x)*3 + c]; }
};

struct GrayImage {
    int h = 0, w = 0;
    std::vector<uint8_t> data; // data[y*w + x]

    GrayImage() = default;
    GrayImage(int h, int w) : h(h), w(w), data(h * w, 0) {}

    uint8_t  get(int y, int x) const { return data[y*w + x]; }
    uint8_t& get(int y, int x)       { return data[y*w + x]; }
};

struct IntImage {
    int h = 0, w = 0;
    std::vector<int> data;

    IntImage() = default;
    IntImage(int h, int w, int fill = 0) : h(h), w(w), data(h * w, fill) {}

    int  get(int y, int x) const { return data[y*w + x]; }
    int& get(int y, int x)       { return data[y*w + x]; }
};

// ----------------------------------------------------------------
// CustomCv — pure C++ image processing (mirrors C# CustomCv)
// ----------------------------------------------------------------
namespace CustomCv {

RgbImage  mediaFilter(const RgbImage& img, int kernelSize = 3);
RgbImage  robustAutolevels(const RgbImage& img, int percent = 5);
GrayImage toGray(const RgbImage& img);
double    kmeansThreshold(const GrayImage& gray);

GrayImage dilate(const GrayImage& bin, int kernelSize = 3);
GrayImage erode(const GrayImage& bin, int kernelSize = 3);
GrayImage closing(const GrayImage& bin, int kernelSize = 5);
GrayImage opening(const GrayImage& bin, int kernelSize = 5);

GrayImage fillHolesByLargestBackground(const GrayImage& mask);
IntImage  connectedComponents(const GrayImage& binary);

std::vector<std::pair<int,int>> labelCounts(const IntImage& labels);
GrayImage maskFromLabel(const IntImage& labels, int labelId);

std::optional<ObjectInfo> getObjectProperties(const IntImage& labels, int labelId);

} // namespace CustomCv
