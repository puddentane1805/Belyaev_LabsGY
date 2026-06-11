#define _USE_MATH_DEFINES // Магия для MSVC, чтобы заработал M_PI
#include "HogDescriptor.h"
#include <cmath>
#include <stdexcept>

std::vector<double> HogDescriptor::compute(const cv::Mat& image, int startX, int startY) {
    if (startX < 0 || startY < 0 || startX + WindowWidth > image.cols || startY + WindowHeight > image.rows) {
        throw std::out_of_range("Окно выходит за пределы изображения.");
    }

    auto gray = extractGrayOpenCvLike(image, startX, startY);

    std::vector<std::vector<double>> gx(WindowHeight, std::vector<double>(WindowWidth, 0.0));
    std::vector<std::vector<double>> gy(WindowHeight, std::vector<double>(WindowWidth, 0.0));
    std::vector<std::vector<double>> magnitude(WindowHeight, std::vector<double>(WindowWidth, 0.0));
    std::vector<std::vector<double>> angle(WindowHeight, std::vector<double>(WindowWidth, 0.0));

    for (int y = 1; y < WindowHeight - 1; ++y) {
        for (int x = 1; x < WindowWidth - 1; ++x) {
            gx[y][x] = gray[y][x + 1] - gray[y][x - 1];
            gy[y][x] = gray[y + 1][x] - gray[y - 1][x];
        }
    }

    for (int y = 0; y < WindowHeight; ++y) {
        for (int x = 0; x < WindowWidth; ++x) {
            double gxx = gx[y][x];
            double gyy = gy[y][x];
            magnitude[y][x] = std::sqrt(gxx * gxx + gyy * gyy);

            double a = std::atan2(gyy, gxx) * 180.0 / M_PI;
            a = std::fmod(a, 180.0);
            if (a < 0) a += 180.0;
            angle[y][x] = a;
        }
    }

    int cellsY = WindowHeight / CellH;
    int cellsX = WindowWidth / CellW;
    std::vector<std::vector<std::vector<double>>> cellHist(cellsY, std::vector<std::vector<double>>(cellsX, std::vector<double>(Bins, 0.0)));
    const double binStep = 180.0 / Bins;

    for (int cy = 0; cy < cellsY; ++cy) {
        for (int cx = 0; cx < cellsX; ++cx) {
            for (int yy = cy * CellH; yy < (cy + 1) * CellH; ++yy) {
                for (int xx = cx * CellW; xx < (cx + 1) * CellW; ++xx) {
                    int bin = static_cast<int>(std::floor(angle[yy][xx] / binStep));
                    if (bin >= Bins) bin = Bins - 1;
                    if (bin < 0) bin = 0;
                    cellHist[cy][cx][bin] += magnitude[yy][xx];
                }
            }
        }
    }

    int blocksY = cellsY - BlockH + 1;
    int blocksX = cellsX - BlockW + 1;
    std::vector<double> features;
    features.reserve(blocksY * blocksX * BlockH * BlockW * Bins);

    for (int by = 0; by < blocksY; ++by) {
        for (int bx = 0; bx < blocksX; ++bx) {
            std::vector<double> block;
            block.reserve(BlockH * BlockW * Bins);

            for (int yy = 0; yy < BlockH; ++yy) {
                for (int xx = 0; xx < BlockW; ++xx) {
                    for (int b = 0; b < Bins; ++b) {
                        block.push_back(cellHist[by + yy][bx + xx][b]);
                    }
                }
            }

            double sumSq = 0.0;
            for (double v : block) sumSq += v * v;
            double norm = std::sqrt(sumSq + 1e-5);

            for (double v : block) {
                features.push_back(v / norm);
            }
        }
    }

    return features;
}

std::vector<std::vector<double>> HogDescriptor::extractGrayOpenCvLike(const cv::Mat& src, int startX, int startY) {
    cv::Rect roi(startX, startY, WindowWidth, WindowHeight);
    cv::Mat cropped = src(roi);

    cv::Mat grayMat;
    cv::cvtColor(cropped, grayMat, cv::COLOR_BGR2RGB);

    std::vector<std::vector<double>> gray(WindowHeight, std::vector<double>(WindowWidth, 0.0));
    for (int y = 0; y < WindowHeight; ++y) {
        for (int x = 0; x < WindowWidth; ++x) {
            cv::Vec3b pixel = grayMat.at<cv::Vec3b>(y, x);
            gray[y][x] = 0.2989 * pixel[0] + 0.5870 * pixel[1] + 0.1140 * pixel[2];
        }
    }
    return gray;
}