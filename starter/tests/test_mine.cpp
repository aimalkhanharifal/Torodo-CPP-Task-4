#include "tinytest.hpp"
#include "trl/convert.hpp"

#include <string>
#include <stdexcept>

using namespace trl;

TEST(converts_valid_v1_settings) {
    const std::string ini =
        "[sorter]\n"
        "mill = Demo Mill\n"
        "firmware = 2.4\n"
        "[reject]\n"
        "stones = yes\n"
        "max_chalk_pct = 20\n";

    const std::string result = convert_v1(ini, "demo.ini");

    CHECK_EQ(result.find("recipe \"Demo Mill legacy settings\" version 2;") != std::string::npos, true);
    CHECK_EQ(result.find("foreign") != std::string::npos, true);
    CHECK_EQ(result.find("chalky") != std::string::npos, true);
}

TEST(rejects_line_without_equals) {
    const std::string ini =
        "[sorter]\n"
        "firmware = 2.4\n"
        "[reject]\n"
        "stones yes\n";

    bool threw = false;

    try {
        convert_v1(ini, "bad.ini");
    } catch (const std::runtime_error&) {
        threw = true;
    }

    CHECK_EQ(threw, true);
}

TEST(rejects_invalid_number) {
    const std::string ini =
        "[sorter]\n"
        "firmware = 2.4\n"
        "[reject]\n"
        "max_yellow = abc\n";

    bool threw = false;

    try {
        convert_v1(ini, "bad_number.ini");
    } catch (const std::runtime_error&) {
        threw = true;
    }

    CHECK_EQ(threw, true);
}

TEST(rejects_invalid_yes_no_value) {
    const std::string ini =
        "[sorter]\n"
        "firmware = 2.4\n"
        "[reject]\n"
        "stones = maybe\n";

    bool threw = false;

    try {
        convert_v1(ini, "bad_value.ini");
    } catch (const std::runtime_error&) {
        threw = true;
    }

    CHECK_EQ(threw, true);
}

TEST(rejects_decimal_lane_number) {
    const std::string ini =
        "[sorter]\n"
        "firmware = 2.4\n"
        "[reject]\n"
        "lanes_off = 1, 1.5, 3\n";

    bool threw = false;

    try {
        convert_v1(ini, "bad_lane.ini");
    } catch (const std::runtime_error&) {
        threw = true;
    }

    CHECK_EQ(threw, true);
}

TINYTEST_MAIN
