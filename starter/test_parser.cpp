// Tests for the parser (rules P1 to P6). Do not change this file.
#include <sstream>
#include <string>
#include <vector>

#include "tinytest.hpp"
#include "trl/lexer.hpp"
#include "trl/parser.hpp"

using namespace trl;

namespace {

// Prints an expression as a bracketed list, for example (+ a (* b c)).
std::string sx(const Expr& e) {
    std::ostringstream os;
    switch (e.kind) {
        case ExprKind::Number: os << e.number << unit_name(e.unit); break;
        case ExprKind::Bool: os << (e.boolean ? "true" : "false"); break;
        case ExprKind::Name: os << e.name; break;
        case ExprKind::Call:
            os << "(call " << e.name;
            for (const auto& a : e.args) os << " " << sx(*a);
            os << ")";
            break;
        case ExprKind::Unary: os << "(" << e.name << " " << sx(*e.args.at(0)) << ")"; break;
        case ExprKind::Binary: os << "(" << e.name << " " << sx(*e.args.at(0)) << " " << sx(*e.args.at(1)) << ")"; break;
        case ExprKind::Between:
            os << "(between " << sx(*e.args.at(0)) << " " << sx(*e.args.at(1)) << " " << sx(*e.args.at(2)) << ")";
            break;
        case ExprKind::In: {
            os << "(in " << sx(*e.args.at(0)) << " {";
            for (std::size_t i = 0; i < e.set.size(); ++i) os << (i ? "," : "") << e.set[i].name;
            os << "})";
            break;
        }
    }
    return os.str();
}

Recipe parse_text(const std::string& src, Diagnostics& d) { return parse(lex(src, d), d); }

// Parses "let x = <text>;" and prints its expression.
std::string tree(const std::string& text) {
    Diagnostics d;
    const Recipe r = parse_text("recipe \"t\" version 2;\nlet x = " + text + ";\n", d);
    if (d.has_errors() || r.statements.size() != 1 || !r.statements[0].expr) return "(parse failed)";
    return sx(*r.statements[0].expr);
}

std::string codes(const Diagnostics& d) {
    std::string out;
    for (const auto& x : d.sorted()) out += x.code + "@" + std::to_string(x.line) + ":" + std::to_string(x.col) + " ";
    return out;
}

}  // namespace

TEST(the_header_gives_the_recipe_name) {
    Diagnostics d;
    const Recipe r = parse_text("recipe \"Dhanvel v2\" version 2;\n", d);
    CHECK_EQ(r.name, std::string("Dhanvel v2"));
    CHECK(r.statements.empty());
    CHECK_EQ(codes(d), std::string(""));
}

TEST(three_kinds_of_statement) {
    Diagnostics d;
    const Recipe r = parse_text(
        "recipe \"t\" version 2;\nlet y = r - b;\nreject \"yellow\" when y > 40;\naccept when lane == 0;\n"
        "reject \"rest\" otherwise;\naccept otherwise;\n",
        d);
    CHECK_EQ(codes(d), std::string(""));
    CHECK_EQ(r.statements.size(), std::size_t(5));
    if (r.statements.size() != 5) return;
    CHECK(r.statements[0].kind == StmtKind::Let);
    CHECK_EQ(r.statements[0].name, std::string("y"));
    CHECK(r.statements[1].kind == StmtKind::Reject);
    CHECK_EQ(r.statements[1].reason, std::string("yellow"));
    CHECK(!r.statements[1].otherwise);
    CHECK(r.statements[2].kind == StmtKind::Accept);
    CHECK(r.statements[2].expr != nullptr);
    CHECK(r.statements[3].otherwise);
    CHECK(r.statements[3].expr == nullptr);
    CHECK(r.statements[4].kind == StmtKind::Accept && r.statements[4].otherwise);
}

TEST(times_binds_tighter_than_plus) {
    CHECK_EQ(tree("a + b * c"), std::string("(+ a (* b c))"));
    CHECK_EQ(tree("a * b + c"), std::string("(+ (* a b) c)"));
}

TEST(operators_of_one_level_group_from_the_left) {
    CHECK_EQ(tree("a - b - c"), std::string("(- (- a b) c)"));
    CHECK_EQ(tree("a / b * c"), std::string("(* (/ a b) c)"));
    CHECK_EQ(tree("a or b or c"), std::string("(or (or a b) c)"));
}

TEST(not_and_or_levels) {
    CHECK_EQ(tree("not a < b and c or d"), std::string("(or (and (not (< a b)) c) d)"));
    CHECK_EQ(tree("a or b and c"), std::string("(or a (and b c))"));
    CHECK_EQ(tree("not not a"), std::string("(not (not a))"));
}

TEST(unary_minus_and_brackets) {
    CHECK_EQ(tree("-(a + 2mm) * 3"), std::string("(* (- (+ a 2mm)) 3)"));
    CHECK_EQ(tree("- - 4%"), std::string("(- (- 4%))"));
}

TEST(between_takes_its_own_and) {
    CHECK_EQ(tree("length between 1mm and 2mm and x"), std::string("(and (between length 1mm 2mm) x)"));
    CHECK_EQ(tree("a + 1 between b and c * 2"), std::string("(between (+ a 1) b (* c 2))"));
}

TEST(sets_and_calls) {
    CHECK_EQ(tree("hint in {stone, husk}"), std::string("(in hint {stone,husk})"));
    CHECK_EQ(tree("max(a, round(b, 1))"), std::string("(call max a (call round b 1))"));
    CHECK_EQ(tree("abs()"), std::string("(call abs)"));
    CHECK_EQ(tree("true and false"), std::string("(and true false)"));
}

TEST(positions_point_at_operators_and_first_tokens) {
    Diagnostics d;
    //                                       123456789012345678901
    const Recipe r = parse_text("recipe \"t\" version 2;\nlet x = (a) + b * c;\n", d);
    CHECK_EQ(codes(d), std::string(""));
    if (r.statements.size() != 1 || !r.statements[0].expr) return;
    const Expr& plus = *r.statements[0].expr;
    CHECK_EQ(plus.name, std::string("+"));
    CHECK_EQ(plus.line, 2);
    CHECK_EQ(plus.col, 13);
    CHECK_EQ(plus.start_col, 9);  // the '(' in front of a
    const Expr& times = *plus.args.at(1);
    CHECK_EQ(times.col, 17);
    CHECK_EQ(times.start_col, 15);
    CHECK_EQ(r.statements[0].name_col, 5);
    CHECK_EQ(r.statements[0].col, 1);
}

TEST(a_missing_semicolon_drops_only_that_statement) {
    Diagnostics d;
    const Recipe r = parse_text(
        "recipe \"t\" version 2;\nreject \"a\" when length < 4mm\nreject \"b\" when chalk > 20%;\naccept otherwise;\n", d);
    CHECK_EQ(codes(d), std::string("E03@3:1 "));
    CHECK_EQ(r.statements.size(), std::size_t(2));
    if (r.statements.size() == 2) CHECK_EQ(r.statements[0].reason, std::string("b"));
}

TEST(after_a_syntax_error_parsing_restarts_after_the_next_semicolon) {
    Diagnostics d;
    const Recipe r = parse_text("recipe \"t\" version 2;\nreject \"a\" when ( length < ; reject \"b\" otherwise;\n", d);
    CHECK_EQ(codes(d), std::string("E03@2:28 "));
    CHECK_EQ(r.statements.size(), std::size_t(1));
    if (r.statements.size() == 1) CHECK_EQ(r.statements[0].reason, std::string("b"));
}

TEST(a_wrong_version_keeps_parsing_but_gives_no_name) {
    Diagnostics d;
    const Recipe r = parse_text("recipe \"x\" version 3;\naccept otherwise;\n", d);
    CHECK_EQ(codes(d), std::string("E08@1:20 "));
    CHECK_EQ(r.name, std::string(""));
    CHECK_EQ(r.statements.size(), std::size_t(1));
}

TEST(the_129th_token_of_a_statement_is_E10) {
    std::string src = "recipe \"t\" version 2;\nreject \"a\" when 0 < 1";
    for (int i = 0; i < 100; ++i) src += " + 1";  // pair i adds tokens 7 + 2i and 8 + 2i
    src += ";\naccept otherwise;\n";
    Diagnostics d;
    const Recipe r = parse_text(src, d);
    // Token 129 is the '+' of pair 61 (counting from 0). Each pair is 4 characters; pair 0 starts at column 22.
    CHECK_EQ(codes(d), std::string("E10@2:") + std::to_string(22 + 4 * 61 + 1) + " ");
    CHECK_EQ(r.statements.size(), std::size_t(1));
}

TEST(comparisons_do_not_chain) {
    Diagnostics d;
    parse_text("recipe \"t\" version 2;\nlet x = 1 < 2 < 3;\n", d);
    CHECK_EQ(codes(d), std::string("E03@2:15 "));
}

TINYTEST_MAIN
