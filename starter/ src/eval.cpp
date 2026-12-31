// eval.cpp - YOU WRITE THIS FILE. Rules R1 to R5 of docs/RECIPE-LANGUAGE.md.
//
// decide() goes through the statements in order (R1). eval() works out one expression for one grain.
// The recipe has already passed check(), so every Expr::vt is filled in and there are no type errors.
// feature_number() in trl/grains.hpp gives a grain's value for every feature except hint.
#include "trl/eval.hpp"

#include <algorithm>
#include <cmath>

namespace trl {

Decision Evaluator::decide(const Grain& g) {
    // TODO (R1, R2)
    (void)g;
    throw std::logic_error("Evaluator::decide() is not written yet (rules R1 to R5)");
}

Evaluator::Value Evaluator::eval(const Expr& e, const Grain& g) {
    // TODO (R3, R4, R5)
    (void)e;
    (void)g;
    return Value{};
}

}  // namespace trl
