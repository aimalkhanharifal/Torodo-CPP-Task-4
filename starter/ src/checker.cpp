
#include "trl/checker.hpp"

#include <cmath>
#include <functional>
#include <map>
#include <string>

#include "trl/grains.hpp"

namespace trl {
namespace {

std::string unit_text(Unit u) {
    const std::string s = unit_name(u);
    return s.empty() ? "a plain number" : s;
}

ValueType error_type() {
    return {Type::Error, Unit::None};
}

ValueType bool_type() {
    return {Type::Bool, Unit::None};
}

ValueType number_type(Unit u) {
    return {Type::Num, u};
}

bool is_error(const ValueType& v) {
    return v.type == Type::Error;
}

bool is_number(const ValueType& v) {
    return v.type == Type::Num;
}

bool same_unit(const ValueType& a, const ValueType& b) {
    return a.unit == b.unit;
}

class Checker {
public:
    explicit Checker(Diagnostics& diagnostics) : d(diagnostics) {}

    void run(Recipe& recipe) {
        bool seen_otherwise = false;
        bool has_otherwise = false;

        for (Stmt& s : recipe.statements) {
            if (seen_otherwise) {
                d.warning(s.line, s.col, "W02",
                          "this statement comes after an otherwise rule and will not run");
            }

            if (s.kind == StmtKind::Let) {
                const bool duplicate =
                    is_feature(s.name) ||
                    is_builtin(s.name) ||
                    lets.count(s.name) != 0;

                if (duplicate) {
                    d.error(s.name_line, s.name_col, "E05",
                            "name '" + s.name + "' is already defined");
                }

                ValueType value = s.expr ? check_expr(*s.expr) : error_type();

                if (!duplicate) {
                    lets.emplace(s.name, value);
                }
            } else {
                if (s.expr) {
                    ValueType condition = check_expr(*s.expr);

                    if (!is_error(condition) && condition.type != Type::Bool) {
                        d.error(s.expr->start_line, s.expr->start_col, "E07",
                                "a rule condition must be true or false");
                    }
                }

                if (s.kind == StmtKind::Reject) {
                    check_reason(s);
                }

                if (s.otherwise) {
                    seen_otherwise = true;
                    has_otherwise = true;
                }
            }
        }

        if (!has_otherwise) {
            d.warning(1, 1, "W01",
                      "the recipe has no otherwise rule; unmatched grains will be accepted");
        }
    }

private:
    Diagnostics& d;
    std::map<std::string, ValueType> lets;

    void check_reason(const Stmt& s) {
        const std::string& reason = s.reason;

        bool valid = !reason.empty() && reason.size() <= 30;

        for (unsigned char ch : reason) {
            if (!((ch >= 'a' && ch <= 'z') ||
                  (ch >= '0' && ch <= '9') ||
                  ch == ' ' || ch == '-')) {
                valid = false;
                break;
            }
        }

        if (!valid) {
            d.error(s.reason_line, s.reason_col, "E11",
                    "reject reason must contain 1 to 30 lowercase letters, digits, spaces or hyphens");
        }
    }

    void report_type_error(const Expr& e, const std::string& message) {
        d.error(e.line, e.col, "E07", message);
    }

    void report_unit_error(const Expr& e, Unit a, Unit b) {
        d.error(e.line, e.col, "E06",
                "incompatible units: " + unit_text(a) +
                " and " + unit_text(b));
    }

    Unit multiplication_unit(Unit a, Unit b, bool& valid) {
        valid = true;

        if (a == Unit::None) return b;
        if (b == Unit::None) return a;

        if (a == Unit::Mm && b == Unit::Mm) {
            return Unit::Mm2;
        }

        valid = false;
        return Unit::None;
    }

    Unit division_unit(Unit a, Unit b, bool& valid) {
        valid = true;

        if (b == Unit::None) return a;
        if (a == b) return Unit::None;

        if (a == Unit::Mm2 && b == Unit::Mm) {
            return Unit::Mm;
        }

        valid = false;
        return Unit::None;
    }

    ValueType check_expr(Expr& e) {
        switch (e.kind) {
        case ExprKind::Number:
            if (e.unit == Unit::Bad) {
                e.vt = error_type();
            } else {
                e.vt = number_type(e.unit);
            }
            return e.vt;

        case ExprKind::Bool:
            e.vt = bool_type();
            return e.vt;

        case ExprKind::Name:
            if (is_feature(e.name)) {
                e.vt = feature_type(e.name);
            } else {
                auto it = lets.find(e.name);

                if (it != lets.end()) {
                    e.vt = it->second;
                } else {
                    d.error(e.line, e.col, "E04",
                            "unknown name '" + e.name + "'");
                    e.vt = error_type();
                }
            }
            return e.vt;

        case ExprKind::Call:
            return check_call(e);

        case ExprKind::Unary:
            return check_unary(e);

        case ExprKind::Binary:
            return check_binary(e);

        case ExprKind::Between:
            return check_between(e);

        case ExprKind::In:
            return check_in(e);
        }

        e.vt = error_type();
        return e.vt;
    }

    ValueType check_unary(Expr& e) {
        if (e.args.size() != 1 || !e.args[0]) {
            e.vt = error_type();
            return e.vt;
        }

        ValueType child = check_expr(*e.args[0]);

        if (is_error(child)) {
            e.vt = error_type();
            return e.vt;
        }

        if (e.name == "not") {
            if (child.type != Type::Bool) {
                report_type_error(e, "'not' requires a true/false value");
                e.vt = error_type();
            } else {
                e.vt = bool_type();
            }
            return e.vt;
        }

        if (e.name == "-") {
            if (!is_number(child)) {
                report_type_error(e, "unary '-' requires a number");
                e.vt = error_type();
            } else {
                e.vt = child;
            }
            return e.vt;
        }

        e.vt = error_type();
        return e.vt;
    }

    ValueType check_binary(Expr& e) {
        if (e.args.size() != 2 || !e.args[0] || !e.args[1]) {
            e.vt = error_type();
            return e.vt;
        }

        ValueType left = check_expr(*e.args[0]);
        ValueType right = check_expr(*e.args[1]);

        if (is_error(left) || is_error(right)) {
            e.vt = error_type();
            return e.vt;
        }

        const std::string& op = e.name;

        if (op == "and" || op == "or") {
            if (left.type != Type::Bool || right.type != Type::Bool) {
                report_type_error(e, "'" + op + "' requires two true/false values");
                e.vt = error_type();
            } else {
                e.vt = bool_type();
            }
            return e.vt;
        }

        if (op == "+" || op == "-") {
            if (!is_number(left) || !is_number(right)) {
                report_type_error(e, "arithmetic requires two numbers");
                e.vt = error_type();
            } else if (!same_unit(left, right)) {
                report_unit_error(e, left.unit, right.unit);
                e.vt = error_type();
            } else {
                e.vt = number_type(left.unit);
            }
            return e.vt;
        }

        if (op == "*" || op == "/") {
            if (!is_number(left) || !is_number(right)) {
                report_type_error(e, "arithmetic requires two numbers");
                e.vt = error_type();
                return e.vt;
            }

            bool valid = false;
            Unit result = (op == "*")
                ? multiplication_unit(left.unit, right.unit, valid)
                : division_unit(left.unit, right.unit, valid);

            if (!valid) {
                report_unit_error(e, left.unit, right.unit);
                e.vt = error_type();
            } else {
                e.vt = number_type(result);
            }
            return e.vt;
        }

        if (op == "<" || op == "<=" || op == ">" ||
            op == ">=" || op == "==" || op == "!=") {
            if (!is_number(left) || !is_number(right)) {
                report_type_error(e, "comparison requires two numbers");
                e.vt = error_type();
            } else if (!same_unit(left, right)) {
                report_unit_error(e, left.unit, right.unit);
                e.vt = error_type();
            } else {
                e.vt = bool_type();
            }
            return e.vt;
        }

        e.vt = error_type();
        return e.vt;
    }

    ValueType check_between(Expr& e) {
        if (e.args.size() != 3 ||
            !e.args[0] || !e.args[1] || !e.args[2]) {
            e.vt = error_type();
            return e.vt;
        }

        ValueType a = check_expr(*e.args[0]);
        ValueType b = check_expr(*e.args[1]);
        ValueType c = check_expr(*e.args[2]);

        if (is_error(a) || is_error(b) || is_error(c)) {
            e.vt = error_type();
            return e.vt;
        }

        if (!is_number(a) || !is_number(b) || !is_number(c)) {
            report_type_error(e, "'between' requires three numbers");
            e.vt = error_type();
        } else if (a.unit != b.unit || a.unit != c.unit) {
            d.error(e.line, e.col, "E06",
                    "'between' requires matching units");
            e.vt = error_type();
        } else {
            e.vt = bool_type();
        }

        return e.vt;
    }

    ValueType check_in(Expr& e) {
        if (e.args.size() != 1 || !e.args[0]) {
            e.vt = error_type();
            return e.vt;
        }

        ValueType subject = check_expr(*e.args[0]);

        bool bad_member = false;

        for (const SetMember& member : e.set) {
            if (!is_hint_value(member.name)) {
                d.error(member.line, member.col, "E04",
                        "unknown hint value '" + member.name + "'");
                bad_member = true;
            }
        }

        if (is_error(subject) || bad_member) {
            e.vt = error_type();
            return e.vt;
        }

        if (subject.type != Type::Sym) {
            report_type_error(e, "'in' requires a hint value");
            e.vt = error_type();
        } else {
            e.vt = bool_type();
        }

        return e.vt;
    }

    ValueType check_call(Expr& e) {
        bool bad_argument = false;
        std::vector<ValueType> values;

        for (auto& arg : e.args) {
            if (!arg) {
                bad_argument = true;
                values.push_back(error_type());
            } else {
                ValueType value = check_expr(*arg);
                if (is_error(value)) bad_argument = true;
                values.push_back(value);
            }
        }

        if (!is_builtin(e.name)) {
            d.error(e.line, e.col, "E04",
                    "unknown function '" + e.name + "'");
            e.vt = error_type();
            return e.vt;
        }

        if (bad_argument) {
            e.vt = error_type();
            return e.vt;
        }

        if (e.name == "abs") {
            if (values.size() != 1 || !is_number(values[0])) {
                report_type_error(e, "abs() requires exactly one number");
                e.vt = error_type();
            } else {
                e.vt = values[0];
            }
            return e.vt;
        }

        if (e.name == "min" || e.name == "max") {
            if (values.size() != 2 ||
                !is_number(values[0]) || !is_number(values[1])) {
                report_type_error(e, e.name + "() requires exactly two numbers");
                e.vt = error_type();
            } else if (!same_unit(values[0], values[1])) {
                report_unit_error(e, values[0].unit, values[1].unit);
                e.vt = error_type();
            } else {
                e.vt = values[0];
            }
            return e.vt;
        }

        if (e.name == "round") {
            if (values.size() != 2 || !is_number(values[0])) {
                report_type_error(e, "round() requires a number and a digits argument");
                e.vt = error_type();
                return e.vt;
            }

            const Expr* digits = e.args[1].get();

            if (!digits ||
                digits->kind != ExprKind::Number ||
                digits->unit != Unit::None ||
                digits->number < 0 ||
                digits->number > 3 ||
                std::floor(digits->number) != digits->number) {
                if (digits) {
                    d.error(digits->start_line, digits->start_col, "E07",
                            "round() digits must be a plain number literal from 0 to 3");
                }
                e.vt = error_type();
            } else {
                e.vt = values[0];
            }
            return e.vt;
        }

        e.vt = error_type();
        return e.vt;
    }
};

} // namespace

void check(Recipe& recipe, Diagnostics& diags) {
    try {
        Checker checker(diags);
        checker.run(recipe);
    } catch (...) {
        // The checker must never allow malformed input to escape.
    }
}

} // namespace trl
