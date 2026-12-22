// uses-cert: stamp-file GOLD 4E57-4EC7-DDFA-6C4E
/// @file
/// Where the settings of following live in NVS, and their layout.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_shell {

/// Key of the record in the namespace of the radio.
constexpr char kAfKey[] = "af";

/// Version, enabled flag and minutes of the return.
constexpr std::uint8_t kAfRecordVersion = 1;
constexpr std::size_t kAfVersionAt = 0;
constexpr std::size_t kAfFollowAt = 1;
constexpr std::size_t kAfMinutesAt = 2;
constexpr std::size_t kAfRecordBytes = kAfMinutesAt + 1;

}  // namespace radio_shell
