#include "AnnotationParser.h"
#include <fstream>
#include <sstream>
#include <filesystem>

std::unordered_map<std::string, std::vector<BoundingBox>> AnnotationParser::parse(const std::string& path) {
    std::unordered_map<std::string, std::vector<BoundingBox>> result;
    std::ifstream infile(path);
    if (!infile.is_open()) return result;

    std::string line;
    while (std::getline(infile, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string rawFileName;
        if (!(ss >> rawFileName)) continue;

        std::string fileName = std::filesystem::path(rawFileName).stem().string();

        int y0, x0, y1, x1;
        if (ss >> y0 >> x0 >> y1 >> x1) {
            result[fileName].push_back({ y0, x0, y1, x1 });
        }
    }
    return result;
}