// parser.hpp - rules P1 to P6 of docs/RECIPE-LANGUAGE.md. You write src/parser.cpp.
#pragma once

#include <vector>

#include "trl/ast.hpp"
#include "trl/diagnostics.hpp"
#include "trl/token.hpp"

namespace trl {

// Builds the tree from the tokens (which end with one Tok::End token).
// Reports E03, E08 and E10. A statement with a syntax error is reported and left out (rule P4).
// Never throws, whatever the tokens are.
Recipe parse(const std::vector<Token>& tokens, Diagnostics& diags);

}  // namespace trl
