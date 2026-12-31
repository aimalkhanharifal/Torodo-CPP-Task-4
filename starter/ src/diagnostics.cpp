// diagnostics.cpp - This file is complete.
#include "trl/diagnostics.hpp"

#include <algorithm>
#include <tuple>

namespace trl {

void Diagnostics::error(int line, int col, const std::string& code, const std::string& message) {
    items_.push_back(Diagnostic{line, col, false, code, message});
}

void Diagnostics::warning(int line, int col, const std::string& code, const std::string& message) {
    items_.push_back(Diagnostic{line, col, true, code, message});
}

bool Diagnostics::has_errors() const {
    return std::any_of(items_.begin(), items_.end(), [](const Diagnostic& d) { return !d.warning; });
}

std::vector<Diagnostic> Diagnostics::sorted() const {
    std::vector<Diagnostic> out = items_;
    std::stable_sort(out.begin(), out.end(), [](const Diagnostic& a, const Diagnostic& b) {
        return std::tie(a.line, a.col, a.code) < std::tie(b.line, b.col, b.code);
    });
    return out;
}

std::string format_diagnostic(const std::string& file, const Diagnostic& d) {
    return file + ":" + std::to_string(d.line) + ":" + std::to_string(d.col) + ": " +
           (d.warning ? "warning " : "error ") + d.code + ": " + d.message;
}

}  // namespace trl
