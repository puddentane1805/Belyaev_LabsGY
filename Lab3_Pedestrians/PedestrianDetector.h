#pragma once
#include "Types.h"
#include "LinearSvmModel.h"
#include <opencv2/opencv.hpp>
#include <vector>

class PedestrianDetector {
public:
    PedestrianDetector(const std::string& modelPath);

    std::vector<Detection> detect(const cv::Mat& image, int stepSize = 8, double threshold = 0.0, double nmsIouThreshold = 0.3);

    static std::vector<Detection> nonMaxSuppression(std::vector<Detection> detections, double iouThreshold = 0.3);
    static ImageMetrics calculateMetrics(const std::vector<BoundingBox>& gtBoxes, const std::vector<Detection>& detections);
    static cv::Mat drawResult(const cv::Mat& source, const std::vector<Detection>& detections, const std::vector<BoundingBox>& gtBoxes = {});

private:
    LinearSvmModel _model;
};