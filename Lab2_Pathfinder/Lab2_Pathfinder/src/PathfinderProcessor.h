#pragma once
#include <string>
#include <vector>
#include "CustomCv.h"
#include "ObjectInfo.h"

// ----------------------------------------------------------------
// Results passed back to the UI layer
// ----------------------------------------------------------------
struct StepImage {
    RgbImage  image;
    std::string text;
};

struct ProcessingResult {
    std::vector<StepImage> steps;
    RgbImage               resultImage;
    bool                   hasResult = false;
    std::string            status    = "Готово";
};

// ----------------------------------------------------------------
// Main processing function
// ----------------------------------------------------------------
ProcessingResult processImage(const RgbImage& original);
