// grains.hpp - the grain feature table. This file is complete.
#pragma once

#include <string>
#include <vector>

#include "trl/ast.hpp"

namespace trl {

struct Grain {
    long id = 0;
    double lane = 0;
    std::string hint;  // kernel, paddy, stone or husk
    double length = 0, width = 0, area = 0;
    double r = 0, g = 0, b = 0;
    double chalk = 0;
};

// Reads id,lane,hint,length,width,area,r,g,b,chalk. Throws std::runtime_error on a bad row.
std::vector<Grain> load_grains(const std::string& path);

// The features a recipe may use, and their types (rule C1).
bool is_feature(const std::string& name);
ValueType feature_type(const std::string& name);
double feature_number(const Grain& g, const std::string& name);  // all features except hint

// The values allowed inside "hint in { ... }".
bool is_hint_value(const std::string& name);

// The built-in functions: abs, min, max, round.
bool is_builtin(const std::string& name);

}  // namespace trl
