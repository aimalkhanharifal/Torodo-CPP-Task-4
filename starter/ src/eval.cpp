
#include "trl/eval.hpp"

#include <algorithm>
#include <cmath>

namespace trl {

Decision Evaluator::decide(const Grain& g) {
    lets_.clear();

    for (const Stmt& s : recipe_.statements) {
        if (s.kind == StmtKind::Let) {
            if (s.expr) {
                Value v = eval(*s.expr, g);
                lets_[s.name] = v;
            }
            continue;
        }

        bool matches = s.otherwise;

        if (!s.otherwise && s.expr) {
            Value condition = eval(*s.expr, g);
            matches = condition.b;
        }

        if (matches) {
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
        } else {
            auto it = lets_.find(e.name);
            if (it != lets_.end()) {
                return it->second;
            }
            result.type = Type::Num;
            result.num = feature_number(g, e.name);
        }
        return result;

    case ExprKind::Unary: {
        Value child = eval(*e.args[0], g);

        if (e.name == "not") {
            result.type = Type::Bool;
            result.b = !child.b;
        } else {
            result.type = Type::Num;
            result.num = -child.num;
        }
        return result;
    }

    case ExprKind::Binary: {
        const std::string& op = e.name;

        Value left = eval(*e.args[0], g);

        if (op == "and" && !left.b) {
            result.type = Type::Bool;
            result.b = false;
            return result;
        }

        if (op == "or" && left.b) {
            result.type = Type::Bool;
            result.b = true;
            return result;
        }

        Value right = eval(*e.args[1], g);

        if (op == "and" || op == "or") {
            result.type = Type::Bool;
            result.b = (op == "and") ? (left.b && right.b)
                                     : (left.b || right.b);
        } else if (op == "+") {
            result.type = Type::Num;
            result.num = left.num + right.num;
        } else if (op == "-") {
            result.type = Type::Num;
            result.num = left.num - right.num;
        } else if (op == "*") {
            result.type = Type::Num;
            result.num = left.num * right.num;
        } else if (op == "/") {
            if (right.num == 0.0) {
                throw RuntimeError("division by zero");
            }
            result.type = Type::Num;
            result.num = left.num / right.num;
        } else {
            result.type = Type::Bool;

            if (op == "<") result.b = left.num < right.num;
            else if (op == "<=") result.b = left.num <= right.num;
            else if (op == ">") result.b = left.num > right.num;
            else if (op == ">=") result.b = left.num >= right.num;
            else if (op == "==") result.b = left.num == right.num;
            else if (op == "!=") result.b = left.num != right.num;
        }

        return result;
    }

    case ExprKind::Between: {
        Value value = eval(*e.args[0], g);
        Value low = eval(*e.args[1], g);
        Value high = eval(*e.args[2], g);

        result.type = Type::Bool;
        result.b = value.num >= low.num && value.num <= high.num;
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
            const double factor = std::pow(10.0, args[1].num);
            result.num = std::round(args[0].num * factor) / factor;
        }

        return result;
    }
    }

    return result;
}

}  // namespace trl
