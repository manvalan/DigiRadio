// uses-cert: stamp-file GOLD 63F5-BDAC-EB0E-ACDA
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

/// A DAB signal with FAST_DECT 7, and its answer.
constexpr std::uint8_t kFastDetect = 7;
constexpr std::string_view kDabSignalAnswer =
    R"({"dab":{"rssi":0,"snr":0,"cnr":0,"fic":0,"fib_errors":0,)"
    R"("fic_errors":false,"acq":false,"valid":false,"fast_detect":7,)"
    R"("tune_index":0}})";

}  // namespace trial_api_test
