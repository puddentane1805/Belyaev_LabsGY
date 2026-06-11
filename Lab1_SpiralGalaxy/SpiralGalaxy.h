#pragma once
#include "GalaxyBase.h"

class SpiralGalaxy : public GalaxyBase {
private:
    int arms;
    double armLength;
    double armWidth;
    double radius;

    static double F(double d, double r) { return std::exp(-d / r); }

public:
    SpiralGalaxy(int width, int height, int arms, double armLength, double armWidth, double radius,
        sf::Color centerColor, sf::Color edgeColor);

    sf::Image render() const override;
};