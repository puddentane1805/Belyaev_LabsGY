#define _USE_MATH_DEFINES
#include <cmath>
#include "SpiralGalaxy.h"

SpiralGalaxy::SpiralGalaxy(int width, int height, int arms, double armLength, double armWidth, double radius, 
                             sf::Color centerColor, sf::Color edgeColor)
    : GalaxyBase(width, height, centerColor, edgeColor), 
      arms(std::max(1, arms)), armLength(std::max(1.0, armLength)), 
      armWidth(std::max(1.0, armWidth)), radius(std::max(1.0, radius)) {}

sf::Image SpiralGalaxy::render() const {
    std::vector<uint8_t> pixels = createBlackBackground();
    addStars(pixels);

    double delta = 0.2 * M_PI * radius;
    std::uniform_real_distribution<double> distZeroOne(0.0, 1.0);

    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            double dx = x - centerX;
            double dy = y - centerY;

            double dCenter = std::sqrt(dx * dx + dy * dy);
            if (dCenter > radius)
                continue;

            double widthFactor = std::max(1.0, armWidth * (dCenter / radius));
            double probability = F(dx * dx, armLength * armLength) * F(dy * dy, widthFactor * widthFactor);

            if (distZeroOne(randomEngine) > probability)
                continue;

            if (arms % 2 == 1 && dx <= 0)
                continue;

            double alphaAngle = (dCenter != 0.0) ? (delta / dCenter) : 0.0;
            double cosA = std::cos(alphaAngle);
            double sinA = std::sin(alphaAngle);

            double xRot = dx * cosA - dy * sinA;
            double yRot = dx * sinA + dy * cosA;

            for (int i = 0; i < arms; ++i) {
                double angle = (2.0 * M_PI / arms) * i;
                double cosArm = std::cos(angle);
                double sinArm = std::sin(angle);

                int finalX = static_cast<int>(std::round(centerX + xRot * cosArm - yRot * sinArm));
                int finalY = static_cast<int>(std::round(centerY + xRot * sinArm + yRot * cosArm));

                sf::Color color = colorGradient(dCenter, radius);
                int alpha = alphaGradient(dCenter, radius);
                blendPixel(pixels, finalX, finalY, color, alpha);
            }
        }
    }

return sf::Image(
    sf::Vector2u{static_cast<unsigned int>(width), static_cast<unsigned int>(height)},
    pixels.data()
);}