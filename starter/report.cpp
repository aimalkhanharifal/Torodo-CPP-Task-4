// report.cpp - This file is complete.
#include "trl/report.hpp"

#include <map>
#include <sstream>

#include "trl/eval.hpp"

namespace trl {

RunReport run_recipe(const Recipe& recipe, const std::vector<Grain>& grains) {
    Evaluator ev(recipe);
    std::ostringstream decisions;
    decisions << "id,decision,reason\n";
    std::map<std::string, long> reasons;  // sorted by byte value, so the summary is the same everywhere
    long accepted = 0, rejected = 0;
    for (const Grain& g : grains) {
        const Decision d = ev.decide(g);
        decisions << g.id << ',' << (d.reject ? "reject" : "accept") << ',' << (d.reject ? d.reason : "-") << '\n';
        if (d.reject) {
            ++rejected;
            ++reasons[d.reason];
        } else {
            ++accepted;
        }
    }
    std::ostringstream line;
    line << "recipe=\"" << recipe.name << "\" grains=" << grains.size() << " accepted=" << accepted
         << " rejected=" << rejected << " reasons=";
    if (reasons.empty()) line << "-";
    bool first = true;
    for (const auto& [reason, count] : reasons) {
        line << (first ? "" : ",") << reason << ':' << count;
        first = false;
    }
    return RunReport{decisions.str(), line.str()};
}

}  // namespace trl
