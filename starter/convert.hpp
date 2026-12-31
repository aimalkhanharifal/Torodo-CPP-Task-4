// convert.hpp - turning an old v1 settings file into a TRL v2 recipe (docs/LEGACY-V1.md).
// You write src/convert.cpp.
#pragma once

#include <string>

namespace trl {

// ini_text is the whole .ini file. file_name (for example "kurmel.ini") is used when the file has no mill name.
// Returns the text of a recipe that makes exactly the same decisions as the old firmware (rule V9).
// Throws std::runtime_error if the file must be refused (rules V3, V5, V6, V7, V8).
std::string convert_v1(const std::string& ini_text, const std::string& file_name);

}  // namespace trl
