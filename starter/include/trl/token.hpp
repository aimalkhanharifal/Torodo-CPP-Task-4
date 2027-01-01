// token.hpp - the pieces the lexer cuts a recipe into.
#pragma once

#include <string>

namespace trl {

enum class Unit { None, Mm, Mm2, Pct, Bad };

enum class Tok { Ident, Keyword, Number, String, Symbol, End };

struct Token {
    Tok kind = Tok::End;
    std::string text;
    double value = 0;
    Unit unit = Unit::None;
    int line = 1;
    int col = 1;
};

// "", "mm", "mm2", "%", "?"
const char* unit_name(Unit u);

}  // namespace trl
