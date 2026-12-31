// convert.cpp - YOU WRITE THIS FILE. Rules V1 to V9 of docs/LEGACY-V1.md.
//
// Read the old settings file (V1 to V6), pick out [sorter] and [reject] (V7, V8), and write a TRL v2
// recipe that makes exactly the old firmware's decisions, in the old firmware's order (V9).
//
// How the result looks (spacing, comments, how you write each rule) is up to you, but it must pass
// trl check with no errors and no warnings. tests/test_convert.cpp and tests/test_runs.cpp check it.
#include "trl/convert.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace trl {

namespace {

// Removes spaces, tabs and carriage returns from both ends.
std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r");
    if (a == std::string::npos) return "";
    const auto b = s.find_last_not_of(" \t\r");
    return s.substr(a, b - a + 1);
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

}  // namespace

std::string convert_v1(const std::string& ini_text, const std::string& file_name) {
    // TODO (V1 to V9)
    (void)ini_text;
    (void)file_name;
    (void)trim;
    (void)lower;
    throw std::runtime_error("convert_v1() is not written yet (docs/LEGACY-V1.md)");
}

}  // namespace trl
