// uses-cert: stamp-file GOLD CAE4-6DBB-5601-B31C
/// @file
/// Values used only by the net_api host tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/ids.hpp"
#include "core/quantity.hpp"

namespace api_test {

/// Softap MAC of the tests: the name takes its last two bytes.
constexpr std::array<std::uint8_t, core::MacAddressTag::kLength> kSoftApMac{
    0x24, 0x6f, 0x28, 0x11, 0x0a, 0x9f};

/// Analog-on time matured on the trial of the tests.
constexpr core::Delay<core::s> kTrialAudio{300};

/// Levels of nesting that are still accepted, the outer object included.
constexpr std::size_t kDeepestAccepted = 4;

/// Members of one object that are still accepted.
constexpr std::size_t kMostMembers = 32;

/// Bytes of the largest body that is still accepted.
constexpr std::size_t kLargestBody = 2048;

/// A route limit above the largest body of the reader's default.
constexpr std::size_t kLargeBodyLimit = 4096;

/// A route limit below the reader's default.
constexpr std::size_t kSmallBodyLimit = 512;

/// A whole negative number.
constexpr std::int64_t kNegativeWhole = -42;

/// A decimal number of the contract, such as a level in dB.
constexpr double kNegativeDecimal = -20.5;

/// A whole number that does not fit 32 bits.
constexpr std::int64_t kBeyondInt32 = 5000000000;

/// The largest number that fits 64 bits.
constexpr std::int64_t kLargestWhole = 9223372036854775807;

/// A number written with an exponent.
constexpr double kExponentValue = 1500;

/// Elements of the list of the array tests.
constexpr std::size_t kListSize = 3;

/// Last element of that list.
constexpr std::int64_t kLastElement = 9;

/// Numbers written by the builder tests.
constexpr double kWholeLevel = -20;
constexpr double kQuarter = 0.25;
constexpr double kHundred = 100;
constexpr double kNegativeZero = -0.0;
constexpr double kTinyNegative = -0.001;
constexpr double kThreeDecimals = 1.239;
constexpr double kHugeWhole = 1e21;

/// Largest unsigned number of 64 bits.
constexpr std::uint64_t kLargestUnsigned = 18446744073709551615U;

/// Smallest signed number of 64 bits.
constexpr std::int64_t kSmallestWhole = -9223372036854775807 - 1;

/// Values of the tuner contract tests, as in the legacy tests.
constexpr std::uint32_t kFmKhz = 101500;
constexpr std::int32_t kRssi = -20;
constexpr std::int32_t kSnr = 25;
constexpr std::int32_t kFreqOff = -4;
constexpr std::uint8_t kVolume = 40;
constexpr std::uint16_t kProgramId = 21;
constexpr std::uint8_t kDabIndex = 12;
constexpr std::uint8_t kFicQuality = 90;
constexpr std::uint32_t kServiceId = 42;
constexpr std::uint32_t kComponentId = 7;
constexpr std::uint32_t kSlideId = 3;

/// Identifiers of the service of the legacy list test.
constexpr std::uint32_t kListedService = 1;
constexpr std::uint32_t kListedComponent = 2;

/// Ends of the tune ranges and an antenna capacitor value.
constexpr std::uint32_t kLowestFmKhz = 64000;
constexpr std::uint32_t kHighestFmKhz = 108000;
constexpr std::uint8_t kHighestDabIndex = 37;
constexpr std::uint8_t kHighestAntcap = 128;
constexpr std::uint32_t kLargestId = 4294967295U;

/// Q of the first band of the factory profile.
constexpr double kFineQ = 1.414;

/// Bodies the iOS app sends, as its JSONEncoder writes them: compact, the
/// keys of its CodingKeys, a nil optional left out. The order of the members
/// is not fixed by Swift.
constexpr std::string_view kAppTuneFm =
    R"({"band":"fm","frequency_khz":101500})";
constexpr std::string_view kAppTuneFmAntcap =
    R"({"band":"fm","frequency_khz":101500,"antcap":128})";
constexpr std::string_view kAppTuneDab = R"({"freq_index":12,"band":"dab"})";
constexpr std::string_view kAppPlay =
    R"({"service_id":42,"component_id":7})";
constexpr std::string_view kAppSeekUp = R"({"direction":"up"})";
constexpr std::string_view kAppSeekDown = R"({"direction":"down"})";
/// Clock reading at which a power command arrives.
constexpr std::uint32_t kCommandAtMs = 12345;

/// Signal of a network seen by a scan, in dBm.
constexpr int kRssiDbm = -48;

/// Channel of a network seen by a scan.
constexpr std::uint8_t kWifiChannel = 6;

/// Time the Wi-Fi changes leave before the restart, of the contract.
constexpr core::Delay<core::s> kRestartDelay{3};

/// Time a fading sleep still has.
constexpr core::Delay<core::s> kSecondsLeft{25};

/// Length of a sleep asked, and the longest one of the contract.
constexpr int kSleepMinutes = 30;
constexpr int kLongestSleepMinutes = 720;

/// 2026-12-23 12:00 UTC, 2026-07-01 10:05 UTC and 2026-12-31 23:30 UTC, in
/// seconds from 1970.
constexpr std::int64_t kWinterNoonUtc = 1798027200;
constexpr std::int64_t kSummerMorningUtc = 1782900300;
constexpr std::int64_t kNewYearUtc = 1798759800;

/// Longest web address of a legacy alarm, and alarms of a full table.
constexpr std::size_t kLegacyUrlBytes = 200;
constexpr std::size_t kLegacyAlarmCount = 8;

/// Age of the last time sample, and the reading of the monotonic clock.
constexpr core::Delay<core::s> kClockAge{12};
constexpr std::uint32_t kUptimeMs = 5000;

/// PTY and clock time of the RDS test.
constexpr std::uint8_t kProgrammeType = 10;
constexpr std::int64_t kClockSeconds = 1797917400;

}  // namespace api_test
