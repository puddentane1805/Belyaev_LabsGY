#define _USE_MATH_DEFINES
#include <cmath>
#include "LenticularGalaxy.h"

LenticularGalaxy::LenticularGalaxy(int width, int height, double a, double b, double edgePower, double angleDegrees, 
                                   sf::Color centerColor, sf::Color edgeColor)
    : GalaxyBase(width, height, centerColor, edgeColor), a(std::max(1.0, a)), b(std::max(1.0, b)), edgePower(edgePower) {
    double angle = M_PI * angleDegrees / 180.0;
    cosA = std::cos(angle);
    sinA = std::sin(angle);
}

sf::Image LenticularGalaxy::render() const {
    std::vector<uint8_t> pixels = createBlackBackground();
    addStars(pixels);

    std::uniform_real_distribution<double> distZeroOne(0.0, 1.0);

    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            double dx = x - centerX;
            double dy = y - centerY;

            double xRot = dx * cosA + dy * sinA;
            double yRot = -dx * sinA + dy * cosA;

            double p = (xRot * xRot) / (a * a) + (yRot * yRot) / (b * b);
            double probability = F(p);

            if (distZeroOne(randomEngine) > probability)
                continue;

            double distanceNorm = std::sqrt(p);
            sf::Color color = colorGradient(distanceNorm, 1.0);
            int alpha = clampToByte(255 * probability);
            blendPixel(pixels, x, y, color, alpha);
        }
    }

return sf::Image(
    sf::Vector2u{static_cast<unsigned int>(width), static_cast<unsigned int>(height)},
    pixels.data()
);}