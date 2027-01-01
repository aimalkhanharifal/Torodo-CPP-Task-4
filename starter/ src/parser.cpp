#include "trl/parser.hpp"

#include <string>
#include <utility>

namespace trl {
namespace {

std::string describe(const Token& t) {
    switch (t.kind) {
        case Tok::End: return "end of file";
        case Tok::String: return "string \"" + t.text + "\"";
        case Tok::Number: return "number " + t.text + unit_name(t.unit);
        default: return "'" + t.text + "'";
    }
}

struct SyntaxError {};
struct LengthError {};

class Parser {
public:
    Parser(const std::vector<Token>& tokens, Diagnostics& diags)
        : t_(tokens), d_(diags) {}

    Recipe parse_recipe() {
        Recipe result;

        if (!is_kw("recipe")) {
            d_.error(peek().line, peek().col, "E08",
                     "recipe header is missing");
        } else {
            begin_statement();

            try {
                take();
                expect(Tok::String, "recipe name");
                std::string name = previous().text;

                expect_kw("version");
                if (peek().kind != Tok::Number) fail("version number");

                Token version = take();

                if (version.value != 2 || version.unit != Unit::None) {
                    d_.error(version.line, version.col, "E08",
                             "only recipe version 2 is supported");
                    recover();
                } else {
                    expect_sym(";");
                    result.name = name;
                }
            } catch (const LengthError&) {
                report_length_error();
                recover();
            } catch (const SyntaxError&) {
                recover();
            }
        }

        while (peek().kind != Tok::End) {
            begin_statement();

            try {
                Stmt s = statement();
                result.statements.push_back(std::move(s));
            } catch (const LengthError&) {
                report_length_error();
                recover();
            } catch (const SyntaxError&) {
                recover();
            }
        }

        return result;
    }

private:
    const Token& peek() const {
        if (p_ - statement_start_ >= 128) {
            throw LengthError{};
        }
        return t_[p_];
    }

    const Token& previous() const {
        return t_[p_ - 1];
    }

    Token take() {
        Token t = peek();
        ++p_;
        return t;
    }

    bool is_kw(const char* s) const {
        return peek().kind == Tok::Keyword && peek().text == s;
    }

    bool is_sym(const char* s) const {
        return peek().kind == Tok::Symbol && peek().text == s;
    }

    bool is_name() const {
        return peek().kind == Tok::Ident;
    }

    void begin_statement() {
        statement_start_ = p_;
    }

    void fail(const std::string& wanted) {
        d_.error(peek().line, peek().col, "E03",
                 "expected " + wanted + " but found " + describe(peek()));
        throw SyntaxError{};
    }

    Token expect(Tok kind, const std::string& wanted) {
        if (peek().kind != kind) fail(wanted);
        return take();
    }

    Token expect_kw(const char* word) {
        if (!is_kw(word)) fail(std::string("'") + word + "'");
        return take();
    }

    Token expect_sym(const char* symbol) {
        if (!is_sym(symbol)) fail(std::string("'") + symbol + "'");
        return take();
    }

    void report_length_error() {
        const Token& t = t_[p_];
        d_.error(t.line, t.col, "E10",
                 "statement exceeds the 128-token limit");
    }

    void recover() {
        while (t_[p_].kind != Tok::End) {
            const Token& t = t_[p_];

            if (t.kind == Tok::Keyword &&
                (t.text == "let" || t.text == "reject" ||
                 t.text == "accept")) {
                return;
            }

            if (t.kind == Tok::Symbol && t.text == ";") {
                ++p_;
                return;
            }

            ++p_;
        }
    }

    Stmt statement() {
        Token first = peek();
        Stmt s;
        s.line = first.line;
        s.col = first.col;

        if (is_kw("let")) {
            take();
            s.kind = StmtKind::Let;

            Token name = expect(Tok::Ident, "name");
            s.name = name.text;
            s.name_line = name.line;
            s.name_col = name.col;

            expect_sym("=");
            s.expr = expr();
            expect_sym(";");
            return s;
        }

        if (is_kw("reject")) {
            take();
            s.kind = StmtKind::Reject;

            Token reason = expect(Tok::String, "reason string");
            s.reason = reason.text;
            s.reason_line = reason.line;
            s.reason_col = reason.col;

            if (is_kw("when")) {
                take();
                s.expr = expr();
            } else if (is_kw("otherwise")) {
                take();
                s.otherwise = true;
            } else {
                fail("'when' or 'otherwise'");
            }

            expect_sym(";");
            return s;
        }

        if (is_kw("accept")) {
            take();
            s.kind = StmtKind::Accept;

            if (is_kw("when")) {
                take();
                s.expr = expr();
            } else if (is_kw("otherwise")) {
                take();
                s.otherwise = true;
            } else {
                fail("'when' or 'otherwise'");
            }

            expect_sym(";");
            return s;
        }

        fail("'let', 'reject' or 'accept'");
        return s;
    }

    ExprPtr make_node(ExprKind kind, const Token& t) {
        ExprPtr e(new Expr);
        e->kind = kind;
        e->line = t.line;
        e->col = t.col;
        e->start_line = t.line;
        e->start_col = t.col;
        return e;
    }

    ExprPtr make_binary(const Token& op, ExprPtr left, ExprPtr right) {
        ExprPtr e = make_node(ExprKind::Binary, op);
        e->name = op.text;
        e->start_line = left->start_line;
        e->start_col = left->start_col;
        e->args.push_back(std::move(left));
        e->args.push_back(std::move(right));
        return e;
    }

    ExprPtr expr() {
        ExprPtr left = and_expr();

        while (is_kw("or")) {
            Token op = take();
            left = make_binary(op, std::move(left), and_expr());
        }

        return left;
    }

    ExprPtr and_expr() {
        ExprPtr left = not_expr();

        while (is_kw("and")) {
            Token op = take();
            left = make_binary(op, std::move(left), not_expr());
        }

        return left;
    }

    ExprPtr not_expr() {
        if (is_kw("not")) {
            Token op = take();
            ExprPtr e = make_node(ExprKind::Unary, op);
            e->name = "not";
            e->args.push_back(not_expr());
            return e;
        }

        return compare();
    }

    ExprPtr compare() {
        ExprPtr left = sum();

        if (is_kw("between")) {
            Token op = take();
            ExprPtr low = sum();

            expect_kw("and");
            ExprPtr high = sum();

            ExprPtr e = make_node(ExprKind::Between, op);
            e->args.push_back(std::move(left));
            e->args.push_back(std::move(low));
            e->args.push_back(std::move(high));
            return e;
        }

        if (is_kw("in")) {
            Token op = take();
            expect_sym("{");

            ExprPtr e = make_node(ExprKind::In, op);
            e->args.push_back(std::move(left));

            Token name = expect(Tok::Ident, "set name");
            e->set.push_back({name.text, name.line, name.col});

            while (is_sym(",")) {
                take();
                name = expect(Tok::Ident, "set name");
                e->set.push_back({name.text, name.line, name.col});
            }

            expect_sym("}");
            return e;
        }

        if (is_sym("<") || is_sym("<=") ||
            is_sym(">") || is_sym(">=") ||
            is_sym("==") || is_sym("!=")) {
            Token op = take();
            return make_binary(op, std::move(left), sum());
        }

        return left;
    }

    ExprPtr sum() {
        ExprPtr left = product();

        while (is_sym("+") || is_sym("-")) {
            Token op = take();
            left = make_binary(op, std::move(left), product());
        }

        return left;
    }

    ExprPtr product() {
        ExprPtr left = unary();

        while (is_sym("*") || is_sym("/")) {
            Token op = take();
            left = make_binary(op, std::move(left), unary());
        }

        return left;
    }

    ExprPtr unary() {
        if (is_sym("-")) {
            Token op = take();
            ExprPtr e = make_node(ExprKind::Unary, op);
            e->name = "-";
            e->args.push_back(unary());
            return e;
        }

        return primary();
    }

    ExprPtr primary() {
        if (peek().kind == Tok::Number) {
            Token t = take();
            ExprPtr e = make_node(ExprKind::Number, t);
            e->number = t.value;
            e->unit = t.unit;
            return e;
        }

        if (is_kw("true") || is_kw("false")) {
            Token t = take();
            ExprPtr e = make_node(ExprKind::Bool, t);
            e->boolean = (t.text == "true");
            return e;
        }

        if (is_name()) {
            Token name = take();

            if (is_sym("(")) {
                take();
                ExprPtr e = make_node(ExprKind::Call, name);
                e->name = name.text;

                if (!is_sym(")")) {
                    e->args.push_back(expr());

                    while (is_sym(",")) {
                        take();
                        e->args.push_back(expr());
                    }
                }

                expect_sym(")");
                return e;
            }

            ExprPtr e = make_node(ExprKind::Name, name);
            e->name = name.text;
            return e;
        }

        if (is_sym("(")) {
            Token open = take();
            ExprPtr e = expr();
            expect_sym(")");
            e->start_line = open.line;
            e->start_col = open.col;
            return e;
        }

        fail("expression");
        return nullptr;
    }

    const std::vector<Token>& t_;
    Diagnostics& d_;
    std::size_t p_ = 0;
    std::size_t statement_start_ = 0;
};

} // namespace

Recipe parse(const std::vector<Token>& tokens, Diagnostics& diags) {
    try {
        Parser parser(tokens, diags);
        return parser.parse_recipe();
    } catch (...) {
        // A damaged token stream must never escape parse().
        return Recipe{};
    }
}

} // namespace trl
