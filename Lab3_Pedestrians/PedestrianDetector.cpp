#include "PedestrianDetector.h"
#include "HogDescriptor.h"
#include <cmath>

PedestrianDetector::PedestrianDetector(const std::string& modelPath) {
    _model = LinearSvmModel::load(modelPath);
}

std::vector<Detection> PedestrianDetector::detect(const cv::Mat& image, int stepSize, double threshold, double nmsIouThreshold) {
    // Явно берем значения констант, чтобы MSVC не ругался
    const int patchH = static_cast<int>(HogDescriptor::WindowHeight);
    const int patchW = static_cast<int>(HogDescriptor::WindowWidth);
    std::vector<Detection> candidates;

    if (image.rows < patchH || image.cols < patchW) {
        return candidates;
    }

    for (int x = 0; x <= image.cols - patchW; x += stepSize) {
        std::vector<double> features = HogDescriptor::compute(image, x, 0);
        double score = _model.decisionFunction(features);
        if (score > threshold) {
            candidates.push_back({ {0, x, patchH, x + patchW}, score });
        }
    }

    return nonMaxSuppression(candidates, nmsIouThreshold);
}

std::vector<Detection> PedestrianDetector::nonMaxSuppression(std::vector<Detection> detections, double iouThreshold) {
    std::sort(detections.begin(), detections.end(), [](const Detection& a, const Detection& b) {
        return a.score > b.score;
        });

    std::vector<Detection> picked;
    std::vector<bool> suppressed(detections.size(), false);

    for (size_t i = 0; i < detections.size(); ++i) {
        if (suppressed[i]) continue;

        picked.push_back(detections[i]);
        for (size_t j = i + 1; j < detections.size(); ++j) {
            if (!suppressed[j]) {
                if (detections[i].box.iou(detections[j].box) > iouThreshold) {
                    suppressed[j] = true;
                }
            }
        }
    }

    return picked;
}

ImageMetrics PedestrianDetector::calculateMetrics(const std::vector<BoundingBox>& gtBoxes, const std::vector<Detection>& detections) {
    std::vector<bool> matched(gtBoxes.size(), false);
    int tp = 0;

    for (const auto& det : detections) {
        int bestIdx = -1;
        for (size_t i = 0; i < gtBoxes.size(); ++i) {
            int diffX = std::abs(det.box.x0 - gtBoxes[i].x0);
            if (diffX <= 40) {
                bestIdx = static_cast<int>(i);
                break;
            }
        }

        if (bestIdx >= 0 && !matched[bestIdx]) {
            tp++;
            matched[bestIdx] = true;
        }
    }

    int gt = static_cast<int>(gtBoxes.size());
    int detCount = static_cast<int>(detections.size());
    return ImageMetrics{ gt, detCount, tp, detCount - tp, gt - tp };
}

cv::Mat PedestrianDetector::drawResult(const cv::Mat& source, const std::vector<Detection>& detections, const std::vector<BoundingBox>& gtBoxes) {
    cv::Mat result = source.clone();

    for (const auto& d : detections) {
        cv::rectangle(result, cv::Point(d.box.x0, d.box.y0), cv::Point(d.box.x1, d.box.y1), cv::Scalar(0, 255, 0), 2);
    }

    for (const auto& b : gtBoxes) {
        cv::rectangle(result, cv::Point(b.x0, b.y0), cv::Point(b.x1, b.y1), cv::Scalar(255, 0, 0), 2);
    }

    return result;
}