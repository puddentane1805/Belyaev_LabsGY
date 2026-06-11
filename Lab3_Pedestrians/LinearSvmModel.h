#pragma once
#include <string>
#include <vector>

class LinearSvmModel {
public:
    double intercept;
    std::vector<double> weights;

    static LinearSvmModel load(const std::string& path);
    double decisionFunction(const std::vector<double>& features) const;
};