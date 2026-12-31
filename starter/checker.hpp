// checker.hpp - rules C1 to C8 of docs/RECIPE-LANGUAGE.md. You write src/checker.cpp.
#pragma once

#include "trl/ast.hpp"
#include "trl/diagnostics.hpp"

namespace trl {

// Checks names, types and units, and fills in Expr::vt for every expression.
// Reports E04, E05, E06, E07, E11, W01 and W02. Never throws.
void check(Recipe& recipe, Diagnostics& diags);

}  // namespace trl
