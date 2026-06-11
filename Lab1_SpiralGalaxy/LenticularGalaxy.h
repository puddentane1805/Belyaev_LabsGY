#pragma once
#include "GalaxyBase.h"

class LenticularGalaxy : public GalaxyBase {
private:
    double a;
    double b;
    double edgePower;
    double cosA;
    double sinA;

    double F(double p) const { return std::exp(-std::pow(p, edgePower)); }

public:
    LenticularGalaxy(int width, int height, double a, double b, double edgePower, double angleDegrees,
        sf::Color centerColor, sf::Color edgeColor);

    sf::Image render() const override;
};