// uses-cert: stamp-file GOLD 733C-CD52-F157-A901
/// @file
/// Texts and values of the tests of the trial routes. Data only.
#pragma once

#include <cstdint>
#include <string_view>

namespace trial_api_test {

/// 0x1712, written both ways, and texts that are not 16-bit numbers.
constexpr std::uint16_t kNumber = 0x1712;
constexpr std::string_view kHexText = "0x1712";
constexpr std::string_view kDecimalText = "5906";
constexpr std::string_view kTooBigText = "65536";
constexpr std::string_view kNotANumber = "0x17z2";

/// Queries with and without the address.
constexpr std::string_view kQuery = "x=1&addr=0x1712";
constexpr std::string_view kQueryWithout = "address=0x1712";

/// Bodies of a write.
constexpr std::uint16_t kValue = 1;
constexpr std::string_view kWriteBody = R"({"addr":"0x1712","value":1})";
constexpr std::string_view kNoValueBody = R"({"addr":5906})";
constexpr std::string_view kNegativeBody = R"({"addr":5906,"value":-1})";

/// The path of the property route.
constexpr char kPropertyPath[] = "/api/trial/property";

/// Answers.
constexpr std::string_view kPropertyAnswer =
    R"({"addr":5906,"value":1,"hex":"0x0001"})";
constexpr std::string_view kStateAnswer =
    R"({"fallback":false,"fm":[],"dab":[{"addr":5906,"value":1,)"
    R"("hex":"0x0001"}]})";

}  // namespace trial_api_test
