// uses-cert: stamp-file GOLD 6BCC-0B1B-64E5-E9D5
/// @file
/// Sample values of the DSP features contract tests.
#pragma once

#include <array>

namespace api_test {

/// A key with a value at each limit and one just outside each.
// uses-cert: stamp GOLD 1036-5B00-171A-1536
struct KeyLimits {
    /// Name of the member.
    const char* key;
    /// Smallest value taken.
    const char* min;
    /// Largest value taken.
    const char* max;
    /// Value under the smallest.
    const char* below;
    /// Value over the largest.
    const char* above;
};

/// Every numeric key of a change.
constexpr auto kLimits = std::to_array<KeyLimits>({
    {"balance", "-1", "1", "-1.01", "1.01"},
    {"width", "0", "1.5", "-0.01", "1.51"},
    {"bass_intensity", "0", "2", "-0.01", "2.01"},
    {"duck_db", "-40", "0", "-40.1", "0.1"},
    {"toslink_delay_ms", "0", "150", "-1", "151"},
    {"adaptive_strength", "0", "1", "-0.01", "1.01"},
    {"autolevel_max_gain_db", "0", "18", "-0.1", "18.1"},
    {"trim_radio_db", "-24", "12", "-24.1", "12.1"},
    {"trim_bt_db", "-24", "12", "-24.1", "12.1"},
    {"trim_esp32_db", "-24", "12", "-24.1", "12.1"},
    {"eq6_gain_db", "-12", "12", "-12.1", "12.1"},
    {"eq7_hz", "20", "20000", "19", "20001"},
    {"eq8_q", "0.1", "10", "0.09", "10.1"},
    {"eq9_gain_db", "-12", "12", "-12.1", "12.1"},
});

/// Bodies with one wrong member beside a good one.
constexpr auto kWrongBodies = std::to_array<const char*>(
    {"x", "[]", R"({"balance":0,"mono":1})",
     R"({"balance":0,"loudness":"true"})", R"({"balance":0,"test":"noise"})",
     R"({"balance":0,"test":1})", R"({"balance":"0"})",
     R"({"balance":0,"width":9})"});

/// The state of the S31 as it starts.
constexpr char kDefaultJson[] =
    R"({"balance":0.00,"width":1.00,"mono":false,"loudness":false,)"
    R"("night_mode":false,"bass_enhancer":false,"bass_intensity":1.00,)"
    R"("duck_db":-12.00,"toslink_delay_ms":0.00,"adaptive":false,)"
    R"("adaptive_strength":0.50,"autolevel_max_gain_db":6.00,)"
    R"("trim_radio_db":0.00,"trim_bt_db":0.00,"trim_esp32_db":0.00,)"
    R"("eq6_gain_db":0.00,"eq6_hz":1000.00,"eq6_q":1.00,)"
    R"("eq7_gain_db":0.00,"eq7_hz":1000.00,"eq7_q":1.00,)"
    R"("eq8_gain_db":0.00,"eq8_hz":1000.00,"eq8_q":1.00,)"
    R"("eq9_gain_db":0.00,"eq9_hz":1000.00,"eq9_q":1.00,)"
    R"("adaptive_content":"unknown",)"
    R"("adaptive_gains_db":[0.00,0.00,0.00,0.00],)"
    R"("foreign_program":false,"test":"off"})";

}  // namespace api_test
