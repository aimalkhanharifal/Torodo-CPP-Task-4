// cli.cpp - the trl command-line tool. This file is complete.
//
//   trl check   <recipe.trl>                              print diagnostics; exit 0 if there are no errors
//   trl run     <recipe.trl> <grains.csv> <output-folder>  write <stem>_decisions.csv and <stem>_summary.txt
//   trl convert <legacy.ini> [<out.trl>]                   turn an old v1 settings file into a recipe
//
// Exit codes: 0 fine, 1 the recipe or file has errors, 2 wrong arguments, 3 runtime error while running.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "trl/checker.hpp"
#include "trl/convert.hpp"
#include "trl/eval.hpp"
#include "trl/grains.hpp"
#include "trl/lexer.hpp"
#include "trl/parser.hpp"
#include "trl/report.hpp"

using namespace trl;

namespace {

std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

// Lexes, parses and checks. Prints every diagnostic. Returns false if there were errors.
bool front_end(const std::string& path, Recipe& recipe) {
    Diagnostics diags;
    const auto tokens = lex(read_file(path), diags);
    recipe = parse(tokens, diags);
    check(recipe, diags);
    for (const Diagnostic& d : diags.sorted()) std::cout << format_diagnostic(path, d) << "\n";
    return !diags.has_errors();
}

int usage() {
    std::cerr << "usage:\n  trl check <recipe.trl>\n  trl run <recipe.trl> <grains.csv> <output-folder>\n"
                 "  trl convert <legacy.ini> [<out.trl>]\n";
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) return usage();
    const std::string cmd = argv[1];
    try {
        if (cmd == "check" && argc == 3) {
            Recipe recipe;
            const bool ok = front_end(argv[2], recipe);
            if (ok) std::cout << argv[2] << ": ok\n";
            return ok ? 0 : 1;
        }
        if (cmd == "run" && argc == 5) {
            Recipe recipe;
            if (!front_end(argv[2], recipe)) {
                std::cerr << "trl: the recipe has errors, nothing was run\n";
                return 1;
            }
            const auto grains = load_grains(argv[3]);
            const RunReport report = run_recipe(recipe, grains);
            const std::filesystem::path out_dir(argv[4]);
            std::filesystem::create_directories(out_dir);
            const std::string stem = std::filesystem::path(argv[2]).stem().string();
            std::ofstream(out_dir / (stem + "_decisions.csv"), std::ios::binary) << report.decisions_csv;
            std::ofstream(out_dir / (stem + "_summary.txt"), std::ios::binary) << report.summary << "\n";
            std::cout << report.summary << "\n";
            return 0;
        }
        if (cmd == "convert" && (argc == 3 || argc == 4)) {
            const std::string name = std::filesystem::path(argv[2]).filename().string();
            const std::string text = convert_v1(read_file(argv[2]), name);
            if (argc == 4) {
                const std::filesystem::path out(argv[3]);
                if (out.has_parent_path()) std::filesystem::create_directories(out.parent_path());
                std::ofstream(out, std::ios::binary) << text;
            } else {
                std::cout << text;
            }
            return 0;
        }
        return usage();
    } catch (const RuntimeError& e) {
        std::cerr << "trl: runtime error: " << e.what() << "\n";
        return 3;
    } catch (const std::exception& e) {
        std::cerr << "trl: " << e.what() << "\n";
        return 1;
    }
}
