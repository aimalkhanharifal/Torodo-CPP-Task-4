// lexer.cpp - rules L1 to L8 of docs/RECIPE-LANGUAGE.md. This file is complete.
#include "trl/lexer.hpp"

#include <cctype>
#include <cstdlib>
#include <set>

namespace trl {

const char* unit_name(Unit u) {
    switch (u) {
        case Unit::None: return "";
        case Unit::Mm: return "mm";
        case Unit::Mm2: return "mm2";
        case Unit::Pct: return "%";
        case Unit::Bad: return "?";
    }
    return "?";
}

namespace {

bool is_keyword(const std::string& s) {
    static const std::set<std::string> words{"recipe", "version", "let", "reject", "accept", "when", "otherwise",
                                             "and", "or", "not", "between", "in", "true", "false"};
    return words.count(s) > 0;
}

bool ident_start(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool ident_char(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }
bool digit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }

}  // namespace

std::vector<Token> lex(const std::string& src, Diagnostics& diags) {
    std::vector<Token> out;
    std::size_t i = 0;
    int line = 1, col = 1;
    const std::size_t n = src.size();
    auto advance = [&]() {
        if (src[i] == '\n') {
            ++line;
            col = 1;
        } else {
            ++col;
        }
        ++i;
    };

    while (i < n) {
        const char c = src[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
            continue;
        }
        if (c == '#') {
            while (i < n && src[i] != '\n') advance();
            continue;
        }
        Token t;
        t.line = line;
        t.col = col;
        if (ident_start(c)) {
            while (i < n && ident_char(src[i])) {
                t.text += src[i];
                advance();
            }
            t.kind = is_keyword(t.text) ? Tok::Keyword : Tok::Ident;
            out.push_back(t);
            continue;
        }
        if (digit(c)) {
            while (i < n && digit(src[i])) {
                t.text += src[i];
                advance();
            }
            if (i + 1 < n && src[i] == '.' && digit(src[i + 1])) {
                t.text += '.';
                advance();
                while (i < n && digit(src[i])) {
                    t.text += src[i];
                    advance();
                }
            }
            t.kind = Tok::Number;
            t.value = std::strtod(t.text.c_str(), nullptr);  // never throws; huge numbers become infinity
            if (i < n && src[i] == '%') {
                t.unit = Unit::Pct;
                advance();
            } else if (i < n && ident_char(src[i])) {
                std::string suffix;
                while (i < n && ident_char(src[i])) {
                    suffix += src[i];
                    advance();
                }
                if (suffix == "mm") t.unit = Unit::Mm;
                else if (suffix == "mm2") t.unit = Unit::Mm2;
                else {
                    t.unit = Unit::Bad;
                    diags.error(t.line, t.col, "E09", "unknown unit '" + suffix + "'");
                }
            }
            out.push_back(t);
            continue;
        }
        if (c == '"') {
            advance();
            std::string text;
            while (i < n && src[i] != '"' && src[i] != '\n') {
                text += src[i];
                advance();
            }
            if (i < n && src[i] == '"') {
                advance();
                t.kind = Tok::String;
                t.text = text;
                out.push_back(t);
            } else {
                diags.error(t.line, t.col, "E02", "string is not closed on this line");
            }
            continue;
        }
        if (i + 1 < n) {
            const std::string two = src.substr(i, 2);
            if (two == "<=" || two == ">=" || two == "==" || two == "!=") {
                t.kind = Tok::Symbol;
                t.text = two;
                advance();
                advance();
                out.push_back(t);
                continue;
            }
        }
        if (std::string("(){},;=+-*/<>").find(c) != std::string::npos) {
            t.kind = Tok::Symbol;
            t.text = std::string(1, c);
            advance();
            out.push_back(t);
            continue;
        }
        diags.error(t.line, t.col, "E01", std::string("unexpected character '") + c + "'");
        advance();
    }
    Token end;
    end.kind = Tok::End;
    end.line = line;
    end.col = col;
    out.push_back(end);
    return out;
}

}  // namespace trl
