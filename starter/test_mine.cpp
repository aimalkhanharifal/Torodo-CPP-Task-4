// YOUR tests. Write at least eight real tests here.
//
// Cover at least one situation from each group (work out every expected answer by hand in a comment):
//   parser:    a statement that ends exactly at token 128; 'not' in front of 'between'; a call inside a set test
//   checker:   a let that holds hint; mm2 / mm2; round(x, 3) on a percentage; an unknown name inside min()
//   evaluator: round of a negative half (-0.25 to 1 decimal); 'or' that must not look at its right side
//   converter: a file with only [sorter]; lanes_off with spaces and an empty item; firmware exactly 2.0
//   runs:      a tiny grain table you write yourself (in a std::vector<Grain>) through run_recipe()
//
// Tip: look at tests/test_eval.cpp and tests/test_convert.cpp for small helpers you can copy.
#include "tinytest.hpp"
#include "trl/lexer.hpp"

using namespace trl;

TEST(placeholder_replace_me) {
    Diagnostics d;
    CHECK_EQ(lex("", d).size(), std::size_t(1));
}

TINYTEST_MAIN
