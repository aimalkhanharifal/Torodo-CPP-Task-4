// Tests for the checker (rules C1 to C8). Do not change this file.
#include <fstream>
#include <sstream>
#include <string>

#include "tinytest.hpp"
#include "trl/checker.hpp"
#include "trl/lexer.hpp"
#include "trl/parser.hpp"

using namespace trl;

namespace {

struct Checked {
    Recipe recipe;
    Diagnostics diags;
};

Checked check_text(const std::string& src) {
    Checked c;
    c.recipe = parse(lex(src, c.diags), c.diags);
    check(c.recipe, c.diags);
    return c;
}

std::string codes(const Diagnostics& d) {
    std::string out;
    for (const auto& x : d.sorted()) out += x.code + "@" + std::to_string(x.line) + ":" + std::to_string(x.col) + " ";
    return out;
}

// The type of the expression in the first statement of "let x = <text>;".
std::string type_of(const std::string& text) {
    Checked c = check_text("recipe \"t\" version 2;\nlet x = " + text + ";\naccept otherwise;\n");
    if (c.recipe.statements.empty() || !c.recipe.statements[0].expr) return "(parse failed)";
    const ValueType vt = c.recipe.statements[0].expr->vt;
    switch (vt.type) {
        case Type::Error: return "error";
        case Type::Bool: return "bool";
        case Type::Sym: return "hint";
        case Type::Num: return std::string("num") + (vt.unit == Unit::None ? "" : std::string(" ") + unit_name(vt.unit));
    }
    return "?";
}

}  // namespace

TEST(features_have_fixed_types_and_units) {
    CHECK_EQ(type_of("length"), std::string("num mm"));
    CHECK_EQ(type_of("width"), std::string("num mm"));
    CHECK_EQ(type_of("area"), std::string("num mm2"));
    CHECK_EQ(type_of("chalk"), std::string("num %"));
    CHECK_EQ(type_of("r"), std::string("num"));
    CHECK_EQ(type_of("lane"), std::string("num"));
    CHECK_EQ(type_of("hint"), std::string("hint"));
}

TEST(multiplying_and_dividing_units) {
    CHECK_EQ(type_of("length * width"), std::string("num mm2"));
    CHECK_EQ(type_of("area / length"), std::string("num mm"));
    CHECK_EQ(type_of("length / width"), std::string("num"));
    CHECK_EQ(type_of("2 * length"), std::string("num mm"));
    CHECK_EQ(type_of("length / 2"), std::string("num mm"));
    CHECK_EQ(type_of("chalk * 2"), std::string("num %"));
    CHECK_EQ(type_of("chalk / chalk"), std::string("num"));
}

TEST(comparisons_and_logic_give_true_false) {
    CHECK_EQ(type_of("length > 4mm"), std::string("bool"));
    CHECK_EQ(type_of("not (r > g) or true"), std::string("bool"));
    CHECK_EQ(type_of("width between 1mm and 2mm"), std::string("bool"));
    CHECK_EQ(type_of("hint in {stone}"), std::string("bool"));
}

TEST(functions_keep_the_unit) {
    CHECK_EQ(type_of("abs(length - 6mm)"), std::string("num mm"));
    CHECK_EQ(type_of("round(area, 2)"), std::string("num mm2"));
    CHECK_EQ(type_of("min(chalk, 5%)"), std::string("num %"));
    CHECK_EQ(type_of("max(r, 3)"), std::string("num"));
    CHECK_EQ(type_of("-length"), std::string("num mm"));
}

TEST(lets_have_the_type_of_their_expression) {
    Checked c = check_text(
        "recipe \"t\" version 2;\nlet a = length * 2;\nlet ok = a > 3mm;\nlet h = hint;\n"
        "reject \"x\" when ok and h in {stone};\naccept otherwise;\n");
    CHECK_EQ(codes(c.diags), std::string(""));
}

TEST(W01_once_at_1_1_when_there_is_no_otherwise_rule) {
    Checked c = check_text("recipe \"t\" version 2;\nreject \"a\" when chalk > 20%;\nreject \"b\" when r > 200;\n");
    CHECK_EQ(codes(c.diags), std::string("W01@1:1 "));
}

TEST(W02_for_every_statement_after_the_first_otherwise_rule) {
    Checked c = check_text(
        "recipe \"t\" version 2;\naccept otherwise;\nlet a = 1;\nreject \"b\" otherwise;\nreject \"c\" when a > 2;\n");
    CHECK_EQ(codes(c.diags), std::string("W02@3:1 W02@4:1 W02@5:1 "));
}

TEST(an_error_inside_an_expression_is_reported_once) {
    Checked c = check_text(
        "recipe \"t\" version 2;\nlet a = lenght + 1mm * 2;\nreject \"x\" when a > 1 and a < 2;\naccept otherwise;\n");
    CHECK_EQ(codes(c.diags), std::string("E04@2:9 "));
}

TEST(unit_mistakes_are_E06_at_the_operator) {
    Checked c = check_text("recipe \"t\" version 2;\nreject \"x\" when chalk >= 14;\naccept otherwise;\n");
    CHECK_EQ(codes(c.diags), std::string("E06@2:23 "));
}

TEST(a_rule_needs_a_true_false_condition) {
    Checked c = check_text("recipe \"t\" version 2;\nreject \"x\" when (r - b) * 2;\naccept otherwise;\n");
    CHECK_EQ(codes(c.diags), std::string("E07@2:17 "));
}

TEST(reasons_must_be_short_lower_case_words) {
    Checked c = check_text(
        "recipe \"t\" version 2;\nreject \"Stone!\" when hint in {stone};\nreject \"odd shape-2\" when area > 20mm2;\n"
        "accept otherwise;\n");
    CHECK_EQ(codes(c.diags), std::string("E11@2:8 "));
}

TEST(the_dhanvel_recipe_is_clean) {
    std::ifstream in(std::string(TRL_DATA_DIR) + "/recipes/dhanvel_v2.trl", std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    CHECK(!os.str().empty());
    Checked c = check_text(os.str());
    CHECK_EQ(codes(c.diags), std::string(""));
    CHECK_EQ(c.recipe.statements.size(), std::size_t(10));
}

TINYTEST_MAIN
