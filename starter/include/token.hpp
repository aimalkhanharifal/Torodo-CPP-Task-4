// token.hpp - the pieces the lexer cuts a recipe into.
#pragma once

#include <string>

namespace trl {

enum class Unit { None, Mm, Mm2, Pct, Bad };

enum class Tok { Ident, Keyword, Number, String, Symbol, End };

struct Token {
    Tok kind = Tok::End;
    std::string text;       // identifier, keyword, symbol, string contents, or the digits of a number
    double value = 0;       // numbers only
    Unit unit = Unit::None; // numbers only
    int line = 1;
    int col = 1;
};

// "", "mm", "mm2", "%", "?"
const char* unit_name(Unit u);

}  // namespace trl
