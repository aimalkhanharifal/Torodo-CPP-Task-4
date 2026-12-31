// The 40 golden diagnostics cases in data/check (see data/check/CASES.md). Do not change this file.
//
// Each case runs lex + parse + check on cNN_*.trl and compares the sorted diagnostics with cNN_*.expected,
// one per line: "<line>:<col> <error|warning> <code>". Only positions, severities and codes are compared.
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

#include "tinytest.hpp"
#include "trl/checker.hpp"
#include "trl/lexer.hpp"
#include "trl/parser.hpp"

using namespace trl;

namespace {

std::string slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "(missing file " + path + ")";
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

void check_case(const std::string& name) {
    const std::string dir = std::string(TRL_DATA_DIR) + "/check/";
    Diagnostics diags;
    const auto tokens = lex(slurp(dir + name + ".trl"), diags);
    Recipe recipe = parse(tokens, diags);
    check(recipe, diags);
    std::string got;
    for (const Diagnostic& d : diags.sorted())
        got += std::to_string(d.line) + ":" + std::to_string(d.col) + " " + (d.warning ? "warning " : "error ") + d.code + "\n";
    std::string want = slurp(dir + name + ".expected");
    want.erase(std::remove(want.begin(), want.end(), '\r'), want.end());
    CHECK_EQ(got, want);
}

}  // namespace

#define GOLDEN(name) \
    TEST(name) { check_case(#name); }

GOLDEN(c01_minimal_ok)
GOLDEN(c02_no_otherwise)
GOLDEN(c03_missing_header)
GOLDEN(c04_wrong_version)
GOLDEN(c05_version_with_unit)
GOLDEN(c06_header_syntax)
GOLDEN(c07_second_header)
GOLDEN(c08_empty_file)
GOLDEN(c09_unknown_name)
GOLDEN(c10_use_before_let)
GOLDEN(c11_self_reference)
GOLDEN(c12_redefine)
GOLDEN(c13_compare_units)
GOLDEN(c14_add_units)
GOLDEN(c15_multiply_divide)
GOLDEN(c16_condition_not_true_false)
GOLDEN(c17_logic_needs_true_false)
GOLDEN(c18_between)
GOLDEN(c19_in_sets)
GOLDEN(c20_functions)
GOLDEN(c21_round_digits)
GOLDEN(c22_unknown_functions)
GOLDEN(c23_hint_values)
GOLDEN(c24_unary_minus)
GOLDEN(c25_missing_semicolon)
GOLDEN(c26_skip_to_semicolon)
GOLDEN(c27_bad_statement_start)
GOLDEN(c28_chained_comparison)
GOLDEN(c29_empty_set)
GOLDEN(c30_unit_with_space)
GOLDEN(c31_lexer_problems)
GOLDEN(c32_unclosed_string)
GOLDEN(c33_reason_text)
GOLDEN(c34_unreachable)
GOLDEN(c35_unreachable_still_checked)
GOLDEN(c36_long_statement)
GOLDEN(c37_deep_brackets)
GOLDEN(c38_exactly_128_tokens)
GOLDEN(c39_precedence_ok)
GOLDEN(c40_no_cascade_from_lets)

TINYTEST_MAIN
