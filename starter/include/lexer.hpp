// lexer.hpp - rules L1 to L8 of docs/RECIPE-LANGUAGE.md. This file and src/lexer.cpp are complete.
#pragma once

#include <string>
#include <vector>

#include "trl/diagnostics.hpp"
#include "trl/token.hpp"

namespace trl {

// Cuts the source into tokens. Always ends with exactly one Tok::End token.
// Lexical problems (E01, E02, E09) go into diags; lexing always carries on.
std::vector<Token> lex(const std::string& source, Diagnostics& diags);

}  // namespace trl
