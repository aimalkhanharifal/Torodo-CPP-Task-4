// Tests for the lexer (rules L1 to L8). The lexer is complete, so these pass from the start.
// Read them to see how the tests in this kit are written. Do not change this file.
#include <string>
#include <vector>

#include "tinytest.hpp"
#include "trl/lexer.hpp"

using namespace trl;

TEST(numbers_carry_their_units) {
    Diagnostics d;
    const auto t = lex("4.5mm 12% 9mm2 7", d);
    CHECK_EQ(t.size(), std::size_t(5));
    CHECK(t[0].kind == Tok::Number);
    CHECK_NEAR(t[0].value, 4.5, 1e-12);
    CHECK(t[0].unit == Unit::Mm);
    CHECK(t[1].unit == Unit::Pct);
    CHECK(t[2].unit == Unit::Mm2);
    CHECK(t[3].unit == Unit::None);
    CHECK(t[4].kind == Tok::End);
    CHECK(!d.has_errors());
}

TEST(lines_and_columns_count_bytes_from_one) {
    Diagnostics d;
    // A tab is one byte, so it is one column.
    const auto t = lex("recipe \"x\"\n  let\tab = 1;", d);
    CHECK_EQ(t[2].text, std::string("let"));
    CHECK_EQ(t[2].line, 2);
    CHECK_EQ(t[2].col, 3);
    CHECK_EQ(t[3].text, std::string("ab"));
    CHECK_EQ(t[3].col, 7);
    CHECK_EQ(t[4].col, 10);  // '='
}

TEST(keywords_are_case_sensitive) {
    Diagnostics d;
    const auto t = lex("let Let LET", d);
    CHECK(t[0].kind == Tok::Keyword);
    CHECK(t[1].kind == Tok::Ident);
    CHECK(t[2].kind == Tok::Ident);
}

TEST(comments_run_to_the_end_of_the_line) {
    Diagnostics d;
    const auto t = lex("1 # 2 3\n4", d);
    CHECK_EQ(t.size(), std::size_t(3));
    CHECK_NEAR(t[1].value, 4.0, 1e-12);
    CHECK_EQ(t[1].line, 2);
}

TEST(an_unknown_unit_is_E09_and_the_token_stays) {
    Diagnostics d;
    const auto t = lex("4cm", d);
    CHECK_EQ(t.size(), std::size_t(2));
    CHECK(t[0].unit == Unit::Bad);
    const auto all = d.sorted();
    CHECK_EQ(all.size(), std::size_t(1));
    if (all.empty()) return;
    CHECK_EQ(all[0].code, std::string("E09"));
    CHECK_EQ(all[0].col, 1);
}

TEST(unexpected_characters_are_E01_and_lexing_goes_on) {
    Diagnostics d;
    const auto t = lex("a & b", d);
    CHECK_EQ(t.size(), std::size_t(3));
    CHECK_EQ(t[1].text, std::string("b"));
    const auto all = d.sorted();  // keep the vector alive while we look at its elements
    CHECK_EQ(all.size(), std::size_t(1));
    if (all.empty()) return;
    CHECK_EQ(all[0].code, std::string("E01"));
    CHECK_EQ(all[0].col, 3);
}

TEST(an_unclosed_string_is_E02_and_drops_the_rest_of_the_line) {
    Diagnostics d;
    const auto t = lex("x \"abc def\ny", d);
    CHECK_EQ(t.size(), std::size_t(3));
    CHECK_EQ(t[1].text, std::string("y"));
    const auto all = d.sorted();
    CHECK_EQ(all.size(), std::size_t(1));
    if (all.empty()) return;
    CHECK_EQ(all[0].code, std::string("E02"));
    CHECK_EQ(all[0].col, 3);
}

TEST(the_end_token_sits_just_after_the_last_byte) {
    Diagnostics d1, d2;
    const auto a = lex("ab\n", d1);
    CHECK_EQ(a.back().line, 2);
    CHECK_EQ(a.back().col, 1);
    const auto b = lex("ab", d2);
    CHECK_EQ(b.back().line, 1);
    CHECK_EQ(b.back().col, 3);
}

TEST(a_dot_must_be_followed_by_a_digit) {
    Diagnostics d;
    const auto t = lex("4.mm", d);
    CHECK_EQ(t.size(), std::size_t(3));  // 4, mm, end
    CHECK(t[0].unit == Unit::None);
    CHECK(t[1].kind == Tok::Ident);
    const auto all = d.sorted();
    CHECK_EQ(all.size(), std::size_t(1));
    if (all.empty()) return;
    CHECK_EQ(all[0].code, std::string("E01"));
    CHECK_EQ(all[0].col, 2);
}

TINYTEST_MAIN
