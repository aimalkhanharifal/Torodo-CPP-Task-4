// Tests for turning old v1 settings into TRL v2 (docs/LEGACY-V1.md, rules V1 to V9). Do not change this file.
//
// The converted text is free to look however you like. These tests only check that it is a clean recipe
// and that it makes the old firmware's decisions.
#include <string>

#include "tinytest.hpp"
#include "trl/checker.hpp"
#include "trl/convert.hpp"
#include "trl/eval.hpp"
#include "trl/lexer.hpp"
#include "trl/parser.hpp"

using namespace trl;

namespace {

struct Converted {
    Recipe recipe;
    std::string diagnostics;  // every diagnostic, errors and warnings
};

Converted convert_and_check(const std::string& ini, const std::string& file = "test.ini") {
    Converted c;
    Diagnostics d;
    c.recipe = parse(lex(convert_v1(ini, file), d), d);
    check(c.recipe, d);
    for (const Diagnostic& x : d.sorted()) c.diagnostics += format_diagnostic(file, x) + "\n";
    return c;
}

Grain grain() {
    Grain g;
    g.id = 1;
    g.lane = 20;
    g.hint = "kernel";
    g.length = 6.5;
    g.width = 2.0;
    g.area = 10.0;
    g.r = 205;
    g.g = 199;
    g.b = 183;  // r - b = 22
    g.chalk = 2.0;
    return g;
}

std::string decide(const Converted& c, const Grain& g) {
    Evaluator ev(c.recipe);
    const Decision d = ev.decide(g);
    return d.reject ? d.reason : "accept";
}

const std::string kBasic =
    "[sorter]\nmill = Test Mill\nfirmware = 2.0\n[reject]\nlanes_off = 5, 9\nstones = yes\npaddy = yes\nhusk = yes\n"
    "max_yellow = 40\nmin_length_mm = 4.9\nmax_chalk_pct = 15\nmin_width_mm = 1.6\n";

}  // namespace

TEST(the_converted_recipe_is_clean_and_named_after_the_mill) {
    const Converted c = convert_and_check(kBasic);
    CHECK_EQ(c.diagnostics, std::string(""));
    CHECK_EQ(c.recipe.name, std::string("Test Mill legacy settings"));
}

TEST(without_a_mill_name_the_file_name_is_used) {
    const Converted c = convert_and_check("[sorter]\nfirmware = 2.0\n[reject]\nmax_yellow = 40\n", "line4.ini");
    CHECK_EQ(c.recipe.name, std::string("line4.ini legacy settings"));
}

TEST(grains_in_lanes_that_are_off_are_always_accepted) {
    const Converted c = convert_and_check(kBasic);
    Grain g = grain();
    g.hint = "stone";
    g.lane = 9;
    CHECK_EQ(decide(c, g), std::string("accept"));
    g.lane = 10;
    CHECK_EQ(decide(c, g), std::string("foreign"));
}

TEST(rules_run_in_the_old_firmware_order) {
    const Converted c = convert_and_check(kBasic);
    Grain g = grain();
    g.hint = "paddy";
    g.b = 100;  // also very yellow
    CHECK_EQ(decide(c, g), std::string("foreign"));
    g = grain();
    g.b = 100;
    g.length = 3.0;  // yellow and short
    CHECK_EQ(decide(c, g), std::string("discoloured"));
    g = grain();
    g.length = 3.0;
    g.chalk = 30;  // short and chalky
    CHECK_EQ(decide(c, g), std::string("broken"));
    g = grain();
    g.chalk = 30;
    g.width = 1.2;  // chalky and thin
    CHECK_EQ(decide(c, g), std::string("chalky"));
    g = grain();
    g.width = 1.2;
    CHECK_EQ(decide(c, g), std::string("thin"));
    CHECK_EQ(decide(c, grain()), std::string("accept"));
}

TEST(yellow_is_more_than_but_chalk_is_at_least) {
    const Converted c = convert_and_check(kBasic);
    Grain g = grain();
    g.b = g.r - 40;
    CHECK_EQ(decide(c, g), std::string("accept"));
    g.b = g.r - 41;
    CHECK_EQ(decide(c, g), std::string("discoloured"));
    g = grain();
    g.chalk = 15.0;
    CHECK_EQ(decide(c, g), std::string("chalky"));
    g.width = 1.6;
    g.chalk = 2.0;
    CHECK_EQ(decide(c, g), std::string("accept"));  // width exactly 1.6 is not below 1.6
}

TEST(firmware_before_2_rounds_the_length_first) {
    const std::string old_fw = "[sorter]\nfirmware = 1.6\n[reject]\nmin_length_mm = 4.9\n";
    const std::string new_fw = "[sorter]\nfirmware = 2.0\n[reject]\nmin_length_mm = 4.9\n";
    const Converted a = convert_and_check(old_fw);
    const Converted b = convert_and_check(new_fw);
    CHECK_EQ(a.diagnostics, std::string(""));
    Grain g = grain();
    g.length = 4.86;
    CHECK_EQ(decide(a, g), std::string("accept"));  // 4.86 counts as 4.9 on firmware 1.6
    CHECK_EQ(decide(b, g), std::string("broken"));
    g.length = 4.84;
    CHECK_EQ(decide(a, g), std::string("broken"));
}

TEST(decimal_commas_comments_and_capital_letters) {
    const Converted c = convert_and_check(
        "# exported\n[SORTER]\nFirmware = 2,1   ; new board\n\n[Reject]\nMin_Length_MM = 4,9 # from the lab\n"
        "MAX_CHALK_PCT = 12,5\n");
    CHECK_EQ(c.diagnostics, std::string(""));
    Grain g = grain();
    g.length = 4.88;
    CHECK_EQ(decide(c, g), std::string("broken"));
    g = grain();
    g.chalk = 12.5;
    CHECK_EQ(decide(c, g), std::string("chalky"));
    g.chalk = 12.4;
    CHECK_EQ(decide(c, g), std::string("accept"));
}

TEST(the_later_key_wins_and_an_empty_value_means_not_set) {
    const Converted c = convert_and_check(
        "[sorter]\nfirmware = 2.2\n[reject]\nmax_chalk_pct = 30\nmin_width_mm = 1.6\nmax_chalk_pct = 10\n"
        "min_width_mm =\n");
    Grain g = grain();
    g.chalk = 12;
    CHECK_EQ(decide(c, g), std::string("chalky"));
    g = grain();
    g.width = 0.9;
    CHECK_EQ(decide(c, g), std::string("accept"));
}

TEST(yes_and_no_have_several_spellings) {
    const Converted c =
        convert_and_check("[sorter]\nfirmware = 2.0\n[reject]\nstones = TRUE\npaddy = 1\nhusk = No\n");
    Grain g = grain();
    g.hint = "stone";
    CHECK_EQ(decide(c, g), std::string("foreign"));
    g.hint = "paddy";
    CHECK_EQ(decide(c, g), std::string("foreign"));
    g.hint = "husk";
    CHECK_EQ(decide(c, g), std::string("accept"));
}

TEST(unknown_sections_and_keys_are_ignored) {
    const Converted c = convert_and_check(
        "[sorter]\nfirmware = 2.0\nserial = TS64-0001\n[display]\nlanguage = hi\nmax_yellow = 1\n[reject]\n"
        "max_red = 3\nmax_yellow = 50\n");
    CHECK_EQ(c.diagnostics, std::string(""));
    Grain g = grain();
    g.b = g.r - 45;
    CHECK_EQ(decide(c, g), std::string("accept"));
}

TEST(broken_files_are_refused) {
    CHECK_THROWS(convert_v1("[reject]\nmax_yellow = 40\n", "a.ini"));                        // no firmware
    CHECK_THROWS(convert_v1("[sorter]\nfirmware = 2.0\njust some words\n", "a.ini"));        // no '='
    CHECK_THROWS(convert_v1("[sorter]\nfirmware = 2.0\n[reject]\nmax_yellow = 4.0.1\n", "a.ini"));
    CHECK_THROWS(convert_v1("[sorter]\nfirmware = 2.0\n[reject]\nmax_yellow = -4\n", "a.ini"));
    CHECK_THROWS(convert_v1("[sorter]\nfirmware = 2.0\n[reject]\nstones = maybe\n", "a.ini"));
    CHECK_THROWS(convert_v1("[sorter]\nfirmware = 2.0\n[reject]\nlanes_off = 1, 2.5\n", "a.ini"));
    CHECK_THROWS(convert_v1("[sorter]\nfirmware = two\n", "a.ini"));
}

TINYTEST_MAIN
