// eval.hpp - running a checked recipe on grains (rules R1 to R5 of docs/RECIPE-LANGUAGE.md).
// You write src/eval.cpp. Keep the public part of Evaluator as it is; you may change the private part.
#pragma once

#include <map>
#include <stdexcept>
#include <string>

#include "trl/ast.hpp"
#include "trl/grains.hpp"

namespace trl {

struct Decision {
    bool reject = false;
    std::string reason = "-";  // the reject reason, or "-" for accept
};

// Thrown when a recipe cannot be worked out for a grain (rule R5: division by zero).
struct RuntimeError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

class Evaluator {
public:
    // The recipe must have passed check() with no errors. It must stay alive while the Evaluator is used.
    explicit Evaluator(const Recipe& recipe) : recipe_(recipe) {}

    // The decision for one grain (rule R1). Throws RuntimeError (rule R5).
    Decision decide(const Grain& g);

private:
    struct Value {
        Type type = Type::Error;
        double num = 0;
        bool b = false;
        std::string sym;
    };
    Value eval(const Expr& e, const Grain& g);

    const Recipe& recipe_;
    std::map<std::string, Value> lets_;
};

}  // namespace trl
