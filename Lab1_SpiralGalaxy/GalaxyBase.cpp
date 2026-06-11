#include "GalaxyBase.h"

GalaxyBase::GalaxyBase(int width, int height, sf::Color centerColor, sf::Color edgeColor, std::optional<unsigned int> seed)
    : width(width), height(height), centerX(width / 2), centerY(height / 2), 
      centerColor(centerColor), edgeColor(edgeColor) {
    if (seed.has_value()) {
        randomEngine.seed(seed.value());
    } else {
        std::random_device rd;
        randomEngine.seed(rd());
    }
}

uint8_t GalaxyBase::clampToByte(double value) {
    return static_cast<uint8_t>(std::clamp(std::round(value), 0.0, 255.0));
}

sf::Color GalaxyBase::colorGradient(double distance, double maxRadius) const {
    double t = std::min(distance / maxRadius, 1.0);
    uint8_t r = clampToByte((1.0 - t) * centerColor.r + t * edgeColor.r);
    uint8_t g = clampToByte((1.0 - t) * centerColor.g + t * edgeColor.g);
    uint8_t b = clampToByte((1.0 - t) * centerColor.b + t * edgeColor.b);
    return sf::Color(r, g, b);
}

uint8_t GalaxyBase::alphaGradient(double distance, double maxRadius) const {
    double t = std::min(distance / maxRadius, 1.0);
    return clampToByte(255.0 * (1.0 - t));
}

std::vector<uint8_t> GalaxyBase::createBlackBackground() const {
    std::vector<uint8_t> pixels(width * height * 4, 0);
    for (size_t i = 3; i < pixels.size(); i += 4) {
        pixels[i] = 255; // Альфа-канал
    }
    return pixels;
}

void GalaxyBase::addStars(std::vector<uint8_t>& pixels, int count) const {
    std::uniform_int_distribution<int> distX(0, width - 1);
    std::uniform_int_distribution<int> distY(0, height - 1);
    std::uniform_int_distribution<int> distBright(120, 255);

    for (int i = 0; i < count; ++i) {
        int x = distX(randomEngine);
        int y = distY(randomEngine);
        uint8_t brightness = static_cast<uint8_t>(distBright(randomEngine));
        
        size_t index = (y * width + x) * 4;
        pixels[index + 0] = brightness; // R
        pixels[index + 1] = brightness; // G
        pixels[index + 2] = brightness; // B
        pixels[index + 3] = 255;        // A
    }
}

void GalaxyBase::blendPixel(std::vector<uint8_t>& pixels, int x, int y, sf::Color color, int alpha) const {
    if (x < 0 || x >= width || y < 0 || y >= height || alpha <= 0)
        return;

    size_t index = (y * width + x) * 4;
    double a = std::min(alpha, 255) / 255.0;

    pixels[index + 0] = clampToByte(color.r * a + pixels[index + 0] * (1.0 - a));
    pixels[index + 1] = clampToByte(color.g * a + pixels[index + 1] * (1.0 - a));
    pixels[index + 2] = clampToByte(color.b * a + pixels[index + 2] * (1.0 - a));
    pixels[index + 3] = 255;
}