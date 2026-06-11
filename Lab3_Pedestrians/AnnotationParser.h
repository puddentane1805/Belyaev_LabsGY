#pragma once
#include "Types.h"
#include <string>
#include <vector>
#include <unordered_map>

class AnnotationParser {
public:
    static std::unordered_map<std::string, std::vector<BoundingBox>> parse(const std::string& path);
};