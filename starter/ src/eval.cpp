
#include "trl/eval.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace trl {

Decision Evaluator::decide(const Grain& g) {
    lets_.clear();

    for (const Stmt& s : recipe_.statements) {
        if (s.kind == StmtKind::Let) {
            if (s.expr) {
                lets_[s.name] = eval(*s.expr, g);
            }
            continue;
        }

        bool fires = s.otherwise;

        if (!fires && s.expr) {
            fires = eval(*s.expr, g).b;
        }

        if (fires) {
            Decision result;

            if (s.kind == StmtKind::Reject) {
                result.reject = true;
                result.reason = s.reason;
            }

            return result;
        }
    }

    return Decision{};
}

Evaluator::Value Evaluator::eval(const Expr& e, const Grain& g) {
    Value result;

    switch (e.kind) {
    case ExprKind::Number:
        result.type = Type::Num;
        result.num = e.number;
        return result;

    case ExprKind::Bool:
        result.type = Type::Bool;
        result.b = e.boolean;
        return result;

    case ExprKind::Name:
        if (e.vt.type == Type::Sym) {
            result.type = Type::Sym;
            result.sym = g.hint;
            return result;
        }

        {
            auto it = lets_.find(e.name);
            if (it != lets_.end()) {
                return it->second;
            }
        }

        result.type = Type::Num;
        result.num = feature_number(g, e.name);
        return result;

    case ExprKind::Unary: {
        Value value = eval(*e.args[0], g);

        if (e.name == "not") {
            result.type = Type::Bool;
            result.b = !value.b;
        } else {
            result.type = Type::Num;
            result.num = -value.num;
        }

        return result;
    }

    case ExprKind::Binary: {
        Value left = eval(*e.args[0], g);

        if (e.name == "and" && !left.b) {
            result.type = Type::Bool;
            result.b = false;
            return result;
        }

        if (e.name == "or" && left.b) {
            result.type = Type::Bool;
            result.b = true;
            return result;
        }

        Value right = eval(*e.args[1], g);

        if (e.name == "and" || e.name == "or") {
            result.type = Type::Bool;
            result.b = (e.name == "and")
                ? left.b && right.b
                : left.b || right.b;
        } else if (e.name == "+") {
            result.type = Type::Num;
            result.num = left.num + right.num;
        } else if (e.name == "-") {
            result.type = Type::Num;
            result.num = left.num - right.num;
        } else if (e.name == "*") {
            result.type = Type::Num;
            result.num = left.num * right.num;
        } else if (e.name == "/") {
            if (right.num == 0.0) {
                std::ostringstream message;
                message << "division by zero at line " << e.line
                        << ", column " << e.col
                        << " for grain " << g.id;
                throw RuntimeError(message.str());
            }

            result.type = Type::Num;
            result.num = left.num / right.num;
        } else {
            result.type = Type::Bool;

            if (e.name == "<") result.b = left.num < right.num;
            else if (e.name == "<=") result.b = left.num <= right.num;
            else if (e.name == ">") result.b = left.num > right.num;
            else if (e.name == ">=") result.b = left.num >= right.num;
            else if (e.name == "==") result.b = left.num == right.num;
            else if (e.name == "!=") result.b = left.num != right.num;
        }

        return result;
    }

    case ExprKind::Between: {
        Value value = eval(*e.args[0], g);
        Value low = eval(*e.args[1], g);
        Value high = eval(*e.args[2], g);

        result.type = Type::Bool;
        result.b = low.num <= value.num && value.num <= high.num;
        return result;
    }

    case ExprKind::In: {
        Value value = eval(*e.args[0], g);

        result.type = Type::Bool;
        result.b = false;

        for (const SetMember& member : e.set) {
            if (value.sym == member.name) {
                result.b = true;
                break;
            }
        }

        return result;
    }

    case ExprKind::Call: {
        std::vector<Value> args;

        for (const auto& arg : e.args) {
            args.push_back(eval(*arg, g));
        }

        result.type = Type::Num;

        if (e.name == "abs") {
            result.num = std::abs(args[0].num);
        } else if (e.name == "min") {
            result.num = std::min(args[0].num, args[1].num);
        } else if (e.name == "max") {
            result.num = std::max(args[0].num, args[1].num);
        } else if (e.name == "round") {
            double factor = std::pow(10.0, args[1].num);
            result.num = std::round(args[0].num * factor) / factor;
        }

        return result;
    }
    }

    return result;
}

}  // namespace trl
