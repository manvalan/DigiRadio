// uses-cert: stamp-file GOLD 26F8-5A82-92E9-B63C
/// @file
/// Values of the Bluetooth tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace api_test {

/// Address of the speaker, and as the app reads it.
constexpr std::array<std::uint8_t, 6> kSpeakerMac{0x00, 0x0C, 0x8A,
                                                  0x78, 0xAB, 0x62};

/// Position of the paired speaker in the list of the module.
constexpr std::uint8_t kPairedIndex = 1;

/// Position of the second device of a list.
constexpr std::uint8_t kSecondIndex = 2;

/// Reconnection attempts the module reports.
constexpr std::uint8_t kReportedAttempts = 3;

/// Longest peer name, in bytes.
constexpr std::size_t kLongestPeerName = 248;

/// The body that asks the most attempts.
constexpr char kMostAttemptsBody[] = R"({"times":15})";

/// The body that admits every codec.
constexpr char kEveryCodecBody[] = R"({"codec_mask":63})";

}  // namespace api_test
