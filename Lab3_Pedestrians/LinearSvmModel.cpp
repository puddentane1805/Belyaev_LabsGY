#include "LinearSvmModel.h"
#include <fstream>
#include <stdexcept>

LinearSvmModel LinearSvmModel::load(const std::string& path) {
    std::ifstream fs(path, std::ios::binary);
    if (!fs.is_open()) {
        throw std::runtime_error("Не удалось открыть файл модели: " + path);
    }

    char magic[8];
    fs.read(magic, 8);
    if (std::string(magic, 8) != "LSVMHOG1") {
        throw std::runtime_error("Неверный формат модели SVM.");
    }

    int n = 0;
    fs.read(reinterpret_cast<char*>(&n), sizeof(int));

    double intercept = 0.0;
    fs.read(reinterpret_cast<char*>(&intercept), sizeof(double));

    std::vector<double> weights(n);
    fs.read(reinterpret_cast<char*>(weights.data()), n * sizeof(double));

    LinearSvmModel model;
    model.intercept = intercept;
    model.weights = std::move(weights);
    return model;
}

// Исправлено: теперь строго один std::vector<double>
double LinearSvmModel::decisionFunction(const std::vector<double>& features) const {
    if (features.size() != weights.size()) {
        throw std::invalid_argument("Неверная длина HOG.");
    }
    double s = intercept;
    for (size_t i = 0; i < features.size(); ++i) {
        s += weights[i] * features[i];
    }
    return s;
}