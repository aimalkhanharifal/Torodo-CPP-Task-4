// compare_rejects - checks that a converted recipe rejects exactly what the old firmware rejected.
// This file is complete.
//
//   compare_rejects <decisions.csv from trl run> <legacy rejects.csv>
//
// Prints a one-line result and up to 10 differences. Exit code 0 only if there are no differences.
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::vector<std::vector<std::string>> read_csv(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::vector<std::vector<std::string>> rows;
    std::string line;
    std::getline(in, line);  // header
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::vector<std::string> f;
        std::stringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) f.push_back(cell);
        rows.push_back(f);
    }
    return rows;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: compare_rejects <decisions.csv> <legacy_rejects.csv>\n";
        return 2;
    }
    try {
        std::map<std::string, std::string> now, before;
        for (const auto& r : read_csv(argv[1]))
            if (r.size() == 3 && r[1] == "reject") now[r[0]] = r[2];
        for (const auto& r : read_csv(argv[2]))
            if (r.size() == 2) before[r[0]] = r[1];
        std::set<std::string> ids;
        for (const auto& kv : now) ids.insert(kv.first);
        for (const auto& kv : before) ids.insert(kv.first);
        long same = 0, other_reason = 0, only_new = 0, only_old = 0;
        std::vector<std::string> shown;
        for (const std::string& id : ids) {
            const bool a = now.count(id) > 0, b = before.count(id) > 0;
            std::string diff;
            if (a && b && now[id] == before[id]) ++same;
            else if (a && b) { ++other_reason; diff = id + ": legacy " + before[id] + ", converted " + now[id]; }
            else if (a) { ++only_new; diff = id + ": legacy accepts, converted rejects (" + now[id] + ")"; }
            else { ++only_old; diff = id + ": legacy rejects (" + before[id] + "), converted accepts"; }
            if (!diff.empty() && shown.size() < 10) shown.push_back(diff);
        }
        const long differences = other_reason + only_new + only_old;
        std::cout << "same=" << same << " different_reason=" << other_reason << " only_converted=" << only_new
                  << " only_legacy=" << only_old << " differences=" << differences << "\n";
        for (const std::string& s : shown) std::cout << "  " << s << "\n";
        return differences == 0 ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "compare_rejects: " << e.what() << "\n";
        return 2;
    }
}
