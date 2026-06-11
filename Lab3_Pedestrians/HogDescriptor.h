#pragma once
#include <vector>
#include <opencv2/opencv.hpp>

class HogDescriptor {
public:
    static constexpr int WindowWidth = 80;
    static constexpr int WindowHeight = 200;

    static std::vector<double> compute(const cv::Mat& image, int startX = 0, int startY = 0);

private:
    static constexpr int CellW = 8;
    static constexpr int CellH = 8;
    static constexpr int BlockW = 2;
    static constexpr int BlockH = 2;
    static constexpr int Bins = 9;

    static std::vector<std::vector<double>> extractGrayOpenCvLike(const cv::Mat& src, int startX, int startY);
};