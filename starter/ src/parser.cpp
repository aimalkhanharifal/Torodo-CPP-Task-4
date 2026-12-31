// parser.cpp - YOU WRITE THIS FILE. Rules P1 to P6 of docs/RECIPE-LANGUAGE.md.
//
// A recursive-descent parser: one function per grammar rule in section 3 of the spec
// (recipe, statement, expr, and_expr, not_expr, compare, sum, product, unary, primary).
//
// What is here already:
//   - describe(), to name a token in an E03 message ("'when'", "number 4mm", "end of file", ...)
//   - a Parser class with small helpers you may keep, change or throw away
//
// Things to get right (each one has tests):
//   - every E03 is reported at the first token that cannot continue the grammar (P4)
//   - after a syntax error the statement is left out and parsing goes on (P4)
//   - the 129th token of a statement gives E10 (P5), so the parser never recurses deeply
//   - line/col and start_line/start_col of every node (P6); tests/test_parser.cpp checks them
//   - parse() must never throw, whatever the tokens are (tests/test_fuzz.cpp)
#include "trl/parser.hpp"

#include <stdexcept>
#include <utility>

namespace trl {

namespace {

std::string describe(const Token& t) {
    switch (t.kind) {
        case Tok::End: return "end of file";
        case Tok::String: return "string \"" + t.text + "\"";
        case Tok::Number: return "number " + t.text + unit_name(t.unit);
        default: return "'" + t.text + "'";
    }
}

// Thrown inside the parser to give up on one statement. Catch it before parse() returns.
struct SyntaxError {};

class Parser {
public:
    Parser(const std::vector<Token>& tokens, Diagnostics& diags) : t_(tokens), d_(diags) {}

    Recipe parse_recipe() {
        // TODO (P1, P2, P4, P5): the header, then statements until Tok::End.
        (void)d_;
        throw std::logic_error("parse() is not written yet (rules P1 to P6)");
    }

private:
    const Token& peek() const { return t_[p_]; }
    bool is_kw(const char* k) const { return peek().kind == Tok::Keyword && peek().text == k; }
    bool is_sym(const char* s) const { return peek().kind == Tok::Symbol && peek().text == s; }

    // Reports E03 at the current token and gives up on the statement.
    [[noreturn]] void fail(const std::string& wanted) {
        d_.error(peek().line, peek().col, "E03", "expected " + wanted + " but found " + describe(peek()));
        throw SyntaxError{};
    }

    // TODO: statement(), the expression functions, recovery (P4) and the token limit (P5).

    const std::vector<Token>& t_;
    Diagnostics& d_;
    std::size_t p_ = 0;
};

}  // namespace

Recipe parse(const std::vector<Token>& tokens, Diagnostics& diags) {
    Parser parser(tokens, diags);
    return parser.parse_recipe();
}

}  // namespace trl
