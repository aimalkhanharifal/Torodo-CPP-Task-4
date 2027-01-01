
#include "trl/convert.hpp"

#include <cctype>
#include <cmath>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace trl {
namespace {

std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r");
    if (a == std::string::npos) return "";
    const auto b = s.find_last_not_of(" \t\r");
    return s.substr(a, b - a + 1);
}

std::string lower(std::string s) {
    for (char& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

double read_number(std::string s) {
    s = trim(s);

    int dots = 0;
    int digits = 0;
    int before = 0;
    int after = 0;

    for (char& c : s) {
        if (c == ',') c = '.';

        if (c == '.') {
            ++dots;
        } else if (c >= '0' && c <= '9') {
            ++digits;
            if (dots == 0) ++before;
            else ++after;
        } else {
            throw std::runtime_error("invalid number: " + s);
        }
    }

    if (digits == 0 || dots > 1 || (dots == 1 && (before == 0 || after == 0)))
        throw std::runtime_error("invalid number: " + s);

    std::size_t used = 0;
    double value = std::stod(s, &used);

    if (used != s.size() || !std::isfinite(value))
        throw std::runtime_error("invalid number: " + s);

    return value;
}

bool read_yes_no(std::string s) {
    s = lower(trim(s));

    if (s == "yes" || s == "true" || s == "1") return true;
    if (s == "no" || s == "false" || s == "0") return false;

    throw std::runtime_error("invalid yes/no value: " + s);
}

std::string number_text(double value) {
    std::ostringstream out;
    out << std::setprecision(15) << value;
    return out.str();
}

std::string quote_name(const std::string& name) {
    if (name.find('"') != std::string::npos)
        throw std::runtime_error("mill name contains a quotation mark");

    return name;
}

} // namespace

std::string convert_v1(const std::string& ini_text,
                       const std::string& file_name) {
    std::map<std::string, std::map<std::string, std::string>> sections;

    std::istringstream input(ini_text);
    std::string line;
    std::string section;

    while (std::getline(input, line)) {
        std::size_t comment = line.find_first_of(";#");
        if (comment != std::string::npos)
            line.erase(comment);

        line = trim(line);
        if (line.empty()) continue;

        if (line.front() == '[' && line.back() == ']') {
            section = lower(trim(line.substr(1, line.size() - 2)));
            continue;
        }

        if (section.empty()) continue;

        const std::size_t equal = line.find('=');
        if (equal == std::string::npos)
            throw std::runtime_error("damaged settings line: " + line);

        std::string key = lower(trim(line.substr(0, equal)));
        std::string value = trim(line.substr(equal + 1));

        sections[section][key] = value;
    }

    const auto sorter = sections.find("sorter");
    if (sorter == sections.end())
        throw std::runtime_error("missing [sorter] section");

    const auto firmware_it = sorter->second.find("firmware");
    if (firmware_it == sorter->second.end() || firmware_it->second.empty())
        throw std::runtime_error("missing firmware setting");

    const double firmware = read_number(firmware_it->second);

    std::string mill = file_name;
    const auto mill_it = sorter->second.find("mill");

    if (mill_it != sorter->second.end() && !mill_it->second.empty())
        mill = mill_it->second;

    mill = quote_name(mill);

    const auto reject_it = sections.find("reject");
    const std::map<std::string, std::string> empty;
    const auto& reject = reject_it == sections.end()
        ? empty : reject_it->second;

    std::ostringstream out;

    out << "# Converted from " << file_name
        << " (firmware " << number_text(firmware) << ").\n";

    out << "recipe \"" << mill << " legacy settings\" version 2;\n";

    // 1. Lanes with disconnected valves are accepted immediately.
    auto lanes_it = reject.find("lanes_off");

    if (lanes_it != reject.end() && !lanes_it->second.empty()) {
        std::istringstream lanes(lanes_it->second);
        std::string item;
        std::vector<std::string> conditions;

        while (std::getline(lanes, item, ',')) {
            item = trim(item);
            if (item.empty()) continue;

            for (char c : item) {
                if (c < '0' || c > '9')
                    throw std::runtime_error("invalid lanes_off value");
            }

            conditions.push_back("lane == " + item);
        }

        if (!conditions.empty()) {
            out << "accept when ";
            for (std::size_t i = 0; i < conditions.size(); ++i) {
                if (i) out << " or ";
                out << conditions[i];
            }
            out << ";\n";
        }
    }

    // 2. Foreign grains.
    for (const std::string& hint : {"stone", "paddy", "husk"}) {
        auto it = reject.find(hint + "s");

        if (it != reject.end() && !it->second.empty() &&
            read_yes_no(it->second)) {
            out << "reject \"foreign\" when hint in {"
                << hint << "};\n";
        }
    }

    // 3. Yellow grains.
    auto yellow = reject.find("max_yellow");
    if (yellow != reject.end() && !yellow->second.empty()) {
        double value = read_number(yellow->second);
        out << "reject \"discoloured\" when r - b > "
            << number_text(value) << ";\n";
    }

    // 4. Broken grains.
    auto length = reject.find("min_length_mm");
    if (length != reject.end() && !length->second.empty()) {
        double value = read_number(length->second);

        if (firmware < 2.0) {
            out << "reject \"broken\" when round(length, 1) < "
                << number_text(value) << "mm;\n";
        } else {
            out << "reject \"broken\" when length < "
                << number_text(value) << "mm;\n";
        }
    }

    // 5. Chalky grains.
    auto chalk = reject.find("max_chalk_pct");
    if (chalk != reject.end() && !chalk->second.empty()) {
        double value = read_number(chalk->second);
        out << "reject \"chalky\" when chalk >= "
            << number_text(value) << "%;\n";
    }

    // 6. Thin grains.
    auto width = reject.find("min_width_mm");
    if (width != reject.end() && !width->second.empty()) {
        double value = read_number(width->second);
        out << "reject \"thin\" when width < "
            << number_text(value) << "mm;\n";
    }

    // 7. All remaining grains are accepted.
    out << "accept otherwise;\n";

    return out.str();
}

} // namespace trl
