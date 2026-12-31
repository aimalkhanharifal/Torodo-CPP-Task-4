// Robustness: the damaged recipes in data/fuzz must never crash the tool. Do not change this file.
//
// For every file: lex + parse + check must not throw (or crash, or hang). Every diagnostic must use a code
// from the spec. If a file has no errors, running it on 300 grains may only throw trl::RuntimeError.
// The checked-build CI job runs this test with AddressSanitizer and UndefinedBehaviorSanitizer.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "tinytest.hpp"
#include "trl/checker.hpp"
#include "trl/eval.hpp"
#include "trl/lexer.hpp"
#include "trl/parser.hpp"

using namespace trl;
namespace fs = std::filesystem;

namespace {

std::vector<fs::path> corpus() {
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(fs::path(TRL_DATA_DIR) / "fuzz"))
        if (e.is_regular_file() && e.path().extension() == ".trl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    return files;
}

std::string slurp(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

}  // namespace

TEST(damaged_recipes_never_break_the_front_end) {
    const std::set<std::string> known{"E01", "E02", "E03", "E04", "E05", "E06", "E07",
                                      "E08", "E09", "E10", "E11", "W01", "W02"};
    const auto files = corpus();
    CHECK(files.size() >= 170);
    for (const fs::path& f : files) {
        try {
            Diagnostics d;
            const auto tokens = lex(slurp(f), d);
            Recipe r = parse(tokens, d);
            check(r, d);
            for (const Diagnostic& x : d.sorted())
                if (!known.count(x.code)) ::tinytest::fail(__FILE__, __LINE__, f.filename().string() + ": unknown code " + x.code);
        } catch (const std::exception& e) {
            ::tinytest::fail(__FILE__, __LINE__, f.filename().string() + ": threw " + e.what());
        } catch (...) {
            ::tinytest::fail(__FILE__, __LINE__, f.filename().string() + ": threw something");
        }
    }
}

TEST(clean_damaged_recipes_run_without_crashing) {
    auto grains = load_grains(std::string(TRL_DATA_DIR) + "/grains/dhanvel.csv");
    grains.resize(300);
    int ran = 0;
    for (const fs::path& f : corpus()) {
        Diagnostics d;
        const auto tokens = lex(slurp(f), d);
        Recipe r = parse(tokens, d);
        check(r, d);
        if (d.has_errors()) continue;
        ++ran;
        try {
            Evaluator ev(r);
            for (const Grain& g : grains) ev.decide(g);
        } catch (const RuntimeError&) {
            // allowed (rule R5)
        } catch (const std::exception& e) {
            ::tinytest::fail(__FILE__, __LINE__, f.filename().string() + ": threw " + e.what());
        }
    }
    CHECK(ran >= 5);
}

TINYTEST_MAIN
