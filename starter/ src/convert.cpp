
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
    const std::size_t first = s.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";

    const std::size_t last = s.find_last_not_of(" \t\r");
    return s.substr(first, last - first + 1);
}

std::string lower(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(
            std::tolower(static_cast<unsigned char>(c)));
    }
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

    if (digits == 0 || dots > 1 ||
        (dots == 1 && (before == 0 || after == 0))) {
        throw std::runtime_error("invalid number: " + s);
    }

    std::size_t used = 0;
    const double value = std::stod(s, &used);

    if (used != s.size() || !std::isfinite(value)) {
        throw std::runtime_error("invalid number: " + s);
    }

    return value;
}

bool read_yes_no(const std::string& value) {
    const std::string s = lower(trim(value));

    if (s == "yes" || s == "true" || s == "1") return true;
    if (s == "no" || s == "false" || s == "0") return false;

    throw std::runtime_error("invalid yes/no value: " + value);
}

std::string number_text(double value) {
    std::ostringstream out;
    out << std::setprecision(15) << value;
    return out.str();
}

bool is_digits(const std::string& s) {
    if (s.empty()) return false;

    for (unsigned char c : s) {
        if (c < '0' || c > '9') return false;
    }

    return true;
}

using Settings = std::map<std::string, std::string>;
using Sections = std::map<std::string, Settings>;

const std::string* find_value(
    const Settings& settings,
    const std::string& key
) {
    auto it = settings.find(key);

    if (it == settings.end() || it->second.empty()) {
        return nullptr;
    }

    return &it->second;
}

} // namespace

std::string convert_v1(
    const std::string& ini_text,
    const std::string& file_name
) {
    Sections sections;
    std::string current_section;

    std::istringstream input(ini_text);
    std::string line;

    // V1-V4: Read sections, settings and comments.
    while (std::getline(input, line)) {
        const std::size_t comment = line.find_first_of(";#");

        if (comment != std::string::npos) {
            line.erase(comment);
        }

        line = trim(line);

        if (line.empty()) continue;

        if (line.front() == '[' && line.back() == ']') {
            current_section =
                lower(trim(line.substr(1, line.size() - 2)));
            continue;
        }

        const std::size_t equal = line.find('=');

        if (equal == std::string::npos) {
            throw std::runtime_error(
                "damaged settings line: " + line);
        }

        // Settings before the first section are ignored.
        if (current_section.empty()) continue;

        const std::string key =
            lower(trim(line.substr(0, equal)));

        const std::string value =
            trim(line.substr(equal + 1));

        if (!key.empty()) {
            // Later settings replace earlier settings.
            sections[current_section][key] = value;
        }
    }

    // V7: Firmware is required in [sorter].
    const auto sorter_it = sections.find("sorter");

    if (sorter_it == sections.end()) {
        throw std::runtime_error("missing [sorter] section");
    }

    const std::string* firmware_text =
        find_value(sorter_it->second, "firmware");

    if (!firmware_text) {
        throw std::runtime_error("missing firmware setting");
    }

    const double firmware = read_number(*firmware_text);

    // V7: Use mill name, or the settings filename.
    std::string mill = file_name;

    const std::string* mill_text =
        find_value(sorter_it->second, "mill");

    if (mill_text) {
        mill = *mill_text;
    }

    if (mill.find('"') != std::string::npos) {
        throw std::runtime_error(
            "mill name cannot contain a quotation mark");
    }

    const auto reject_it = sections.find("reject");
    const Settings empty_settings;

    const Settings& reject =
        reject_it == sections.end()
            ? empty_settings
            : reject_it->second;

    std::ostringstream out;

    out << "# Converted from " << file_name
        << " (firmware " << number_text(firmware) << ").\n";

    out << "recipe \"" << mill
        << " legacy settings\" version 2;\n";

    // V8 order 1: Accept lanes with disconnected valves.
    const std::string* lanes_text =
        find_value(reject, "lanes_off");

    if (lanes_text) {
        std::istringstream lane_input(*lanes_text);
        std::string item;
        std::vector<std::string> lanes;

        while (std::getline(lane_input, item, ',')) {
            item = trim(item);

            // Empty items are ignored.
            if (item.empty()) continue;

            if (!is_digits(item)) {
                throw std::runtime_error(
                    "invalid lanes_off value: " + item);
            }

            lanes.push_back(item);
        }

        if (!lanes.empty()) {
            out << "accept when ";

            for (std::size_t i = 0; i < lanes.size(); ++i) {
                if (i != 0) out << " or ";
                out << "lane == " << lanes[i];
            }

            out << ";\n";
        }
    }

    // V8 order 2: Foreign grains.
    const std::vector<std::string> foreign_hints = {
        "stone", "paddy", "husk"
    };

    for (const std::string& hint : foreign_hints) {
        const std::string* setting =
            find_value(reject, hint + "s");

        if (setting && read_yes_no(*setting)) {
            out << "reject \"foreign\" when hint in {"
                << hint << "};\n";
        }
    }

    // V8 order 3: Yellow grains.
    const std::string* yellow =
        find_value(reject, "max_yellow");

    if (yellow) {
        const double value = read_number(*yellow);

        out << "reject \"discoloured\" when r - b > "
            << number_text(value) << ";\n";
    }

    // V8 order 4: Broken grains.
    const std::string* length =
        find_value(reject, "min_length_mm");

    if (length) {
        const double value = read_number(*length);

        if (firmware < 2.0) {
            out << "reject \"broken\" when round(length, 1) < "
                << number_text(value) << "mm;\n";
        } else {
            out << "reject \"broken\" when length < "
                << number_text(value) << "mm;\n";
        }
    }

    // V8 order 5: Chalky grains.
    const std::string* chalk =
        find_value(reject, "max_chalk_pct");

    if (chalk) {
        const double value = read_number(*chalk);

        out << "reject \"chalky\" when chalk >= "
            << number_text(value) << "%;\n";
    }

    // V8 order 6: Thin grains.
    const std::string* width =
        find_value(reject, "min_width_mm");

    if (width) {
        const double value = read_number(*width);

        out << "reject \"thin\" when width < "
            << number_text(value) << "mm;\n";
    }

    // V8 order 7: Accept everything else.
    out << "accept otherwise;\n";

    return out.str();
}

} // namespace trl
