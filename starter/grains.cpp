// grains.cpp - This file is complete.
#include "trl/grains.hpp"

#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace trl {

namespace {

const std::map<std::string, ValueType>& features() {
    static const std::map<std::string, ValueType> f{
        {"length", {Type::Num, Unit::Mm}}, {"width", {Type::Num, Unit::Mm}},   {"area", {Type::Num, Unit::Mm2}},
        {"r", {Type::Num, Unit::None}},    {"g", {Type::Num, Unit::None}},     {"b", {Type::Num, Unit::None}},
        {"chalk", {Type::Num, Unit::Pct}}, {"lane", {Type::Num, Unit::None}},  {"hint", {Type::Sym, Unit::None}}};
    return f;
}

}  // namespace

bool is_feature(const std::string& name) { return features().count(name) > 0; }

ValueType feature_type(const std::string& name) { return features().at(name); }

double feature_number(const Grain& g, const std::string& name) {
    if (name == "length") return g.length;
    if (name == "width") return g.width;
    if (name == "area") return g.area;
    if (name == "r") return g.r;
    if (name == "g") return g.g;
    if (name == "b") return g.b;
    if (name == "chalk") return g.chalk;
    if (name == "lane") return g.lane;
    throw std::logic_error("not a number feature: " + name);
}

bool is_hint_value(const std::string& name) {
    return name == "kernel" || name == "paddy" || name == "stone" || name == "husk";
}

bool is_builtin(const std::string& name) {
    return name == "abs" || name == "min" || name == "max" || name == "round";
}

std::vector<Grain> load_grains(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::string line;
    std::getline(in, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != "id,lane,hint,length,width,area,r,g,b,chalk")
        throw std::runtime_error("unexpected header in " + path);
    std::vector<Grain> out;
    int row = 1;
    while (std::getline(in, line)) {
        ++row;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::vector<std::string> f;
        std::stringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) f.push_back(cell);
        if (f.size() != 10) throw std::runtime_error("row " + std::to_string(row) + " does not have 10 fields");
        Grain g;
        g.id = std::stol(f[0]);
        g.lane = std::stod(f[1]);
        g.hint = f[2];
        g.length = std::stod(f[3]);
        g.width = std::stod(f[4]);
        g.area = std::stod(f[5]);
        g.r = std::stod(f[6]);
        g.g = std::stod(f[7]);
        g.b = std::stod(f[8]);
        g.chalk = std::stod(f[9]);
        out.push_back(g);
    }
    return out;
}

}  // namespace trl
