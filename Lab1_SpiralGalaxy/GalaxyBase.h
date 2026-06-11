#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include <vector>
#include <memory>
#include <algorithm>
#include <cmath>

class GalaxyBase {
protected:
    int width;
    int height;
    int centerX;
    int centerY;
    sf::Color centerColor;
    sf::Color edgeColor;
    mutable std::mt19937 randomEngine;

    sf::Color colorGradient(double distance, double maxRadius) const;
    uint8_t alphaGradient(double distance, double maxRadius) const;
    std::vector<uint8_t> createBlackBackground() const;
    void addStars(std::vector<uint8_t>& pixels, int count = 4000) const;
    void blendPixel(std::vector<uint8_t>& pixels, int x, int y, sf::Color color, int alpha) const;
    static uint8_t clampToByte(double value);

public:
    GalaxyBase(int width = 800, int height = 800,
        sf::Color centerColor = sf::Color::White,
        sf::Color edgeColor = sf::Color(0, 100, 255),
        std::optional<unsigned int> seed = std::nullopt);

    virtual ~GalaxyBase() = default;
    virtual sf::Image render() const = 0;
};