// uses-cert: stamp-file GOLD 6091-3B81-BFC1-4CE7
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

/// The paths of the routes.
constexpr char kPropertyPath[] = "/api/trial/property";
constexpr char kRssiPath[] = "/api/trial/rssi";
constexpr char kFactoryPath[] = "/api/trial/factory";
constexpr char kSignalPath[] = "/api/trial/signal";

/// Bodies a write refuses: an address past 16 bits, an empty text.
constexpr std::string_view kTooBigBody = R"({"addr":65536,"value":1})";
constexpr std::string_view kEmptyTextBody = R"({"addr":"","value":1})";

/// A value with hexadecimal letters, and its property answer.
constexpr std::uint16_t kLetterValue = 0xBEEF;
constexpr std::string_view kLetterAnswer =
    R"({"addr":5906,"value":48879,"hex":"0xBEEF"})";

/// Parts of the answers: a DAB write, a fallback, -1.5 dBuV.
constexpr std::string_view kDabBand = R"("band":"dab")";
constexpr std::string_view kFallbackOn = R"("fallback":true)";
constexpr std::int16_t kNegativeRssiQ8 = -384;
constexpr std::string_view kNegativeDbuv = "-1.5";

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

/// FIB errors counted since the tune.
constexpr std::uint16_t kFibErrors = 5;
/// A carrier offset of an FM channel, in ppm.
constexpr std::int32_t kFreqOffset = -9;
/// A DAB signal with its FIB errors and an FM one with its offset.
constexpr std::string_view kBothSignalsAnswer =
    R"({"dab":{"rssi":0,"snr":0,"cnr":0,"fic":0,"fib_errors":5,)"
    R"("fic_errors":false,"acq":false,"valid":false,"fast_detect":null,)"
    R"("tune_index":0},"fm":{"rssi":0,"snr":0,"cnr":0,)"
    R"("freqoff_ppm":-9,"mult":null,"valid":false}})";

}  // namespace trial_api_test
