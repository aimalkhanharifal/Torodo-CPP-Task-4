// diagnostics.hpp - errors and warnings with their position in the recipe file.
#pragma once

#include <string>
#include <vector>

namespace trl {

struct Diagnostic {
    int line = 1;
    int col = 1;
    bool warning = false;
    std::string code;     // "E04", "W01", ...
    std::string message;  // free text for people
};

class Diagnostics {
public:
    void error(int line, int col, const std::string& code, const std::string& message);
    void warning(int line, int col, const std::string& code, const std::string& message);
    bool has_errors() const;
    // Sorted by line, then column, then code.
    std::vector<Diagnostic> sorted() const;

private:
    std::vector<Diagnostic> items_;
};

// "<file>:<line>:<col>: error E04: unknown name 'yelow'"
std::string format_diagnostic(const std::string& file, const Diagnostic& d);

}  // namespace trl
