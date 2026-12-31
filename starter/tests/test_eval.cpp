// Tests for running recipes (rules R1 to R5). Do not change this file.
#include <string>

#include "tinytest.hpp"
#include "trl/checker.hpp"
#include "trl/eval.hpp"
#include "trl/lexer.hpp"
#include "trl/parser.hpp"

using namespace trl;

namespace {

// Lexes, parses and checks a recipe body (the header is added here). Errors make the test fail.
Recipe compile(const std::string& body) {
    Diagnostics d;
    Recipe r = parse(lex("recipe \"t\" version 2;\n" + body, d), d);
    check(r, d);
    for (const Diagnostic& x : d.sorted())
        if (!x.warning) ::tinytest::fail(__FILE__, __LINE__, "recipe has an error: " + format_diagnostic("t", x));
    return r;
}

Grain grain() {
    Grain g;
    g.id = 77;
    g.lane = 10;
    g.hint = "kernel";
    g.length = 6.0;
    g.width = 2.0;
    g.area = 9.5;
    g.r = 200;
    g.g = 195;
    g.b = 178;
    g.chalk = 3.0;
    return g;
}

std::string decide(const std::string& body, const Grain& g) {
    const Recipe r = compile(body);
    Evaluator ev(r);
    const Decision d = ev.decide(g);
    return d.reject ? "reject " + d.reason : "accept " + d.reason;
}

}  // namespace

TEST(the_first_rule_that_fires_decides) {
    const std::string body = "reject \"a\" when length > 5mm;\nreject \"b\" when length > 4mm;\naccept otherwise;\n";
    CHECK_EQ(decide(body, grain()), std::string("reject a"));
    Grain g = grain();
    g.length = 4.5;
    CHECK_EQ(decide(body, g), std::string("reject b"));
    g.length = 3.0;
    CHECK_EQ(decide(body, g), std::string("accept -"));
}

TEST(when_no_rule_fires_the_grain_is_accepted) {
    CHECK_EQ(decide("reject \"a\" when chalk > 50%;\n", grain()), std::string("accept -"));
}

TEST(a_reject_otherwise_rule_gives_its_reason) {
    CHECK_EQ(decide("accept when lane == 3;\nreject \"rest\" otherwise;\n", grain()), std::string("reject rest"));
}

TEST(arithmetic_follows_precedence) {
    CHECK_EQ(decide("accept when 1 + 2 * 3 == 7 and 10 - 4 - 3 == 3 and 8 / 4 / 2 == 1;\nreject \"x\" otherwise;\n",
                    grain()),
             std::string("accept -"));
}

TEST(not_is_looser_than_a_comparison) {
    // not length > 7mm  means  not (length > 7mm)
    CHECK_EQ(decide("reject \"x\" when not length > 7mm;\naccept otherwise;\n", grain()), std::string("reject x"));
}

TEST(and_is_tighter_than_or) {
    CHECK_EQ(decide("reject \"x\" when true or false and false;\naccept otherwise;\n", grain()), std::string("reject x"));
    CHECK_EQ(decide("reject \"x\" when (true or false) and false;\naccept otherwise;\n", grain()),
             std::string("accept -"));
}

TEST(and_and_or_stop_as_soon_as_the_answer_is_known) {
    Grain g = grain();
    g.width = 0;
    CHECK_EQ(decide("reject \"x\" when width > 0mm and length / width > 3;\naccept otherwise;\n", g),
             std::string("accept -"));
    CHECK_EQ(decide("reject \"y\" when width == 0mm or length / width > 3;\naccept otherwise;\n", g),
             std::string("reject y"));
}

TEST(division_by_zero_is_a_runtime_error) {
    Grain g = grain();
    g.width = 0;
    const Recipe r = compile("reject \"x\" when length / width > 3;\naccept otherwise;\n");
    Evaluator ev(r);
    bool threw = false;
    try {
        ev.decide(g);
    } catch (const RuntimeError&) {
        threw = true;
    }
    CHECK(threw);
}

TEST(a_let_is_worked_out_when_reached_even_if_nothing_uses_it) {
    Grain g = grain();
    g.width = 0;
    const Recipe r = compile("let q = length / width;\naccept otherwise;\n");
    Evaluator ev(r);
    CHECK_THROWS(ev.decide(g));
}

TEST(a_let_after_the_deciding_rule_is_never_worked_out) {
    Grain g = grain();
    g.width = 0;
    CHECK_EQ(decide("reject \"z\" when width == 0mm;\nlet q = length / width;\naccept otherwise;\n", g),
             std::string("reject z"));
}

TEST(lets_start_again_for_every_grain) {
    const Recipe r = compile("let y = r - b;\nreject \"yellow\" when y > 40;\naccept otherwise;\n");
    Evaluator ev(r);
    Grain a = grain();
    a.b = 150;  // y = 50
    Grain b = grain();  // y = 22
    CHECK(ev.decide(a).reject);
    CHECK(!ev.decide(b).reject);
    CHECK(ev.decide(a).reject);
}

TEST(between_includes_both_ends) {
    const std::string body = "reject \"x\" when length between 6mm and 7mm;\naccept otherwise;\n";
    Grain g = grain();
    CHECK_EQ(decide(body, g), std::string("reject x"));
    g.length = 7.0;
    CHECK_EQ(decide(body, g), std::string("reject x"));
    g.length = 7.01;
    CHECK_EQ(decide(body, g), std::string("accept -"));
}

TEST(round_takes_halves_away_from_zero) {
    Grain g = grain();
    g.length = 2.25;  // exactly 2.25 in binary, so this is a true half
    CHECK_EQ(decide("accept when round(length, 1) == 2.3mm and round(-length, 1) == -2.3mm;\nreject \"x\" otherwise;\n", g),
             std::string("accept -"));
    g.length = 4.86;
    CHECK_EQ(decide("accept when round(length, 1) == 4.9mm and round(length, 0) == 5mm;\nreject \"x\" otherwise;\n", g),
             std::string("accept -"));
    g.chalk = 0.125;
    CHECK_EQ(decide("accept when round(chalk, 2) == 0.13%;\nreject \"x\" otherwise;\n", g), std::string("accept -"));
}

TEST(abs_min_max_and_minus) {
    CHECK_EQ(decide("accept when abs(length - 8mm) == 2mm and min(r, g) == 195 and max(r, g) == 200 and -length < 0mm;\n"
                    "reject \"x\" otherwise;\n",
                    grain()),
             std::string("accept -"));
}

TEST(hint_sets) {
    Grain g = grain();
    const std::string body = "let h = hint;\nreject \"foreign\" when h in {stone, paddy, husk};\naccept otherwise;\n";
    CHECK_EQ(decide(body, g), std::string("accept -"));
    g.hint = "husk";
    CHECK_EQ(decide(body, g), std::string("reject foreign"));
}

TEST(units_do_not_change_the_numbers) {
    Grain g = grain();
    g.chalk = 12;
    g.length = 4.5;
    CHECK_EQ(decide("accept when chalk >= 12% and length * 2 == 9mm and area == 9.5mm2;\nreject \"x\" otherwise;\n", g),
             std::string("accept -"));
}

TINYTEST_MAIN
