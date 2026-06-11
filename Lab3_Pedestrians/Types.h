#pragma once
#include <algorithm>

struct BoundingBox {
    int y0, x0, y1, x1;

    int width() const { return x1 - x0; }
    int height() const { return y1 - y0; }

    double iou(const BoundingBox& other) const {
        int yA = std::max(y0, other.y0);
        int xA = std::max(x0, other.x0);
        int yB = std::min(y1, other.y1);
        int xB = std::min(x1, other.x1);

        int interW = std::max(0, xB - xA);
        int interH = std::max(0, yB - yA);
        int interArea = interW * interH;

        int areaA = std::max(0, width()) * std::max(0, height());
        int areaB = std::max(0, other.width()) * std::max(0, other.height());

        return interArea / (double)(areaA + areaB - interArea + 1e-5);
    }
};

struct Detection {
    BoundingBox box;
    double score;
};

struct ImageMetrics {
    int groundTruth;
    int detected;
    int truePositive;
    int falsePositive;
    int falseNegative;

    double precision() const { return detected > 0 ? (double)truePositive / detected : 0.0; }
    double recall() const { return groundTruth > 0 ? (double)truePositive / groundTruth : 0.0; }
    double f1() const {
        double p = precision();
        double r = recall();
        return (p + r > 0.0) ? (2.0 * p * r) / (p + r) : 0.0;
    }
};