// report.hpp - running a recipe over a whole grain table and writing the results (rule R6).
// This file and src/report.cpp are complete. trl run and the tests both use it.
#pragma once

#include <string>
#include <vector>

#include "trl/ast.hpp"
#include "trl/grains.hpp"

namespace trl {

struct RunReport {
    std::string decisions_csv;  // "id,decision,reason\n", then one line per grain in table order
    std::string summary;        // one line, without a line break at the end
};

// Runs a checked recipe on every grain, in order. Lets RuntimeError from the evaluator pass through.
RunReport run_recipe(const Recipe& recipe, const std::vector<Grain>& grains);

}  // namespace trl
