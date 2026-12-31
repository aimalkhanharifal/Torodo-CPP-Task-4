// Whole runs on the recorded grain tables. Do not change this file.
//
//   1. data/recipes/dhanvel_v2.trl must give exactly data/expected/dhanvel_v2_*.
//   2. For each mill, the converted legacy settings must reject exactly the grains the old firmware
//      rejected (data/legacy/<mill>_rejects.csv), with the same reason, and accept every other grain.
#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "tinytest.hpp"
#include "trl/checker.hpp"
#include "trl/convert.hpp"
#include "trl/lexer.hpp"
#include "trl/parser.hpp"
#include "trl/report.hpp"

using namespace trl;

namespace {

const std::string kData = TRL_DATA_DIR;

std::string slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    std::string s = os.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

bool compile(const std::string& source, Recipe& recipe) {
    Diagnostics d;
    recipe = parse(lex(source, d), d);
    check(recipe, d);
    for (const Diagnostic& x : d.sorted()) std::cout << "    " << format_diagnostic("recipe", x) << "\n";
    return !d.has_errors();
}

void matches_old_firmware(const std::string& mill) {
    Recipe recipe;
    const std::string text = convert_v1(slurp(kData + "/legacy/" + mill + ".ini"), mill + ".ini");
    CHECK(compile(text, recipe));
    const RunReport report = run_recipe(recipe, load_grains(kData + "/grains/" + mill + ".csv"));

    std::map<std::string, std::string> old_rejects;  // id -> reason
    std::istringstream legacy(slurp(kData + "/legacy/" + mill + "_rejects.csv"));
    std::string line;
    std::getline(legacy, line);
    while (std::getline(legacy, line)) {
        const auto comma = line.find(',');
        if (comma != std::string::npos) old_rejects[line.substr(0, comma)] = line.substr(comma + 1);
    }

    std::istringstream now(report.decisions_csv);
    std::getline(now, line);
    long differences = 0, shown = 0, rows = 0;
    while (std::getline(now, line)) {
        ++rows;
        std::stringstream ss(line);
        std::string id, decision, reason;
        std::getline(ss, id, ',');
        std::getline(ss, decision, ',');
        std::getline(ss, reason);
        const auto it = old_rejects.find(id);
        const std::string before = it == old_rejects.end() ? "accept" : it->second;
        const std::string after = decision == "reject" ? reason : "accept";
        if (before != after) {
            ++differences;
            if (shown++ < 5) std::cout << "    grain " << id << ": old firmware " << before << ", converted " << after << "\n";
        }
    }
    CHECK(rows > 2000);
    CHECK_EQ(differences, 0L);
}

}  // namespace

TEST(dhanvel_v2_gives_the_worked_example) {
    Recipe recipe;
    CHECK(compile(slurp(kData + "/recipes/dhanvel_v2.trl"), recipe));
    const RunReport report = run_recipe(recipe, load_grains(kData + "/grains/dhanvel.csv"));
    CHECK_EQ(report.summary + "\n", slurp(kData + "/expected/dhanvel_v2_summary.txt"));
    CHECK(report.decisions_csv == slurp(kData + "/expected/dhanvel_v2_decisions.csv"));
}

TEST(converted_dhanvel_matches_the_old_firmware) { matches_old_firmware("dhanvel"); }
TEST(converted_ambrakh_matches_the_old_firmware) { matches_old_firmware("ambrakh"); }
TEST(converted_kurmel_matches_the_old_firmware) { matches_old_firmware("kurmel"); }

TINYTEST_MAIN
