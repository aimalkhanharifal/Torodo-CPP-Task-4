// ast.hpp - the tree the parser builds (rule P6 of docs/RECIPE-LANGUAGE.md). This file is complete.
#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "trl/token.hpp"

namespace trl {

// The kinds of value in TRL (rule C1). Error marks a part of a recipe that already has a diagnostic.
enum class Type { Error, Bool, Num, Sym };

struct ValueType {
    Type type = Type::Error;
    Unit unit = Unit::None;  // only for Type::Num
};

enum class ExprKind { Number, Bool, Name, Call, Unary, Binary, Between, In };

struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct SetMember {
    std::string name;
    int line = 1;
    int col = 1;
};

struct Expr {
    ExprKind kind = ExprKind::Number;
    int line = 1, col = 1;              // the node's own token: the operator, keyword, name or number (rule P6)
    int start_line = 1, start_col = 1;  // the first token of the whole expression, including any '(' (rule P6)
    double number = 0;                  // Number
    Unit unit = Unit::None;             // Number
    bool boolean = false;               // Bool
    std::string name;                   // Name; Call (the function); Unary and Binary (the operator: "not", "-", "+", "and", "<=", ...)
    std::vector<ExprPtr> args;          // Call: the arguments; Unary: 1; Binary: left, right; Between: subject, low, high; In: subject
    std::vector<SetMember> set;         // In: the values inside { }
    ValueType vt;                       // filled in by the checker
};

enum class StmtKind { Let, Reject, Accept };

struct Stmt {
    StmtKind kind = StmtKind::Accept;
    int line = 1, col = 1;                // the first token (let / reject / accept)
    std::string name;                     // Let
    int name_line = 1, name_col = 1;      // Let: the name
    std::string reason;                   // Reject
    int reason_line = 1, reason_col = 1;  // Reject: the reason string
    bool otherwise = false;               // Reject and Accept
    ExprPtr expr;                         // Let, and Reject / Accept with "when"
};

struct Recipe {
    std::string name;  // from the header; empty if there is no valid header
    std::vector<Stmt> statements;
};

}  // namespace trl
