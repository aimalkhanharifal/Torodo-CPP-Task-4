// checker.cpp - YOU WRITE THIS FILE. Rules C1 to C8 of docs/RECIPE-LANGUAGE.md.
//
// Walk every statement in order. For each expression, check the children first, then the node itself,
// and store the result in Expr::vt. A node whose child already has an error reports nothing more (C6).
//
// Useful pieces that already exist:
//   is_feature(), feature_type(), is_hint_value(), is_builtin()   in trl/grains.hpp  (rule C1)
//   unit_name()                                                  in trl/token.hpp
//   Diagnostics::error() and Diagnostics::warning()              in trl/diagnostics.hpp
//
// check() must never throw, whatever the recipe looks like (tests/test_fuzz.cpp).
#include "trl/checker.hpp"

#include <map>
#include <string>

#include "trl/grains.hpp"

namespace trl {

namespace {

// "mm", "mm2", "%", or "a plain number" - handy for E06 messages.
std::string unit_text(Unit u) {
    const std::string s = unit_name(u);
    return s.empty() ? "a plain number" : s;
}

}  // namespace

void check(Recipe& recipe, Diagnostics& diags) {
    // TODO (C1 to C8). For now this does nothing, so you can test your parser on its own first.
    (void)recipe;
    (void)diags;
    (void)unit_text;
}

}  // namespace trl
