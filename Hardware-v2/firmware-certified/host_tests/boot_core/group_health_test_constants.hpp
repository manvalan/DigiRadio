// uses-cert: stamp-file GOLD 4C94-4979-A38A-5430
/// @file
/// Values used only by the tests of the grouped health section.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace boot_test {

/// Name of the sample group.
constexpr char kGroupName[] = "services";

/// Value of the first sample part.
constexpr char kFirstPartValue[] = "{\"state\":\"ok\"}";

/// Value of the second sample part.
constexpr char kSecondPartValue[] = "[1,2]";

/// The sample group of the two parts above.
constexpr char kTwoPartsObject[] =
    "{\"stations\":{\"state\":\"ok\"},\"clock\":[1,2]}";

/// The sample group when the first part cannot be written.
constexpr char kFirstNullObject[] = "{\"stations\":null,\"clock\":[1,2]}";

/// Names without a planned quota, one more than a group takes.
constexpr auto kPlainNames = std::to_array<std::string_view>(
    {"a", "b", "c", "d", "e", "f", "g", "h"});

/// Longest value of each of seven parts named by one letter: their equal
/// share of 72 bytes less the quoted name and the colon.
constexpr std::size_t kSevenPartsValueBytes = 68;

/// Longest value of the "playback" part: 80 bytes less the quoted name and
/// the colon.
constexpr std::size_t kPlaybackValueBytes = 69;

/// Names of the parts planned for "services".
constexpr auto kServicesNames = std::to_array<std::string_view>(
    {"stations", "playback", "source", "sleep", "clock", "alarms",
     "profiles"});

/// Longest value of each part of "services", in the order of the names.
constexpr auto kServicesValueBytes = std::to_array<std::size_t>(
    {59, 69, 61, 42, 62, 71, 69});

/// Names of the parts planned for "audio_esp32".
constexpr auto kAudioNames = std::to_array<std::string_view>(
    {"i2s", "web_radio", "phone_audio"});

/// Longest value of each part of "audio_esp32", in the order of the names.
constexpr auto kAudioValueBytes =
    std::to_array<std::size_t>({174, 168, 126});

/// Planned parts that do not fit in one section together.
constexpr auto kOverflowNames = std::to_array<std::string_view>(
    {"i2s", "web_radio", "phone_audio", "playback"});

/// A part name one byte longer than the card accepts.
constexpr char kTooLongPartName[] = "abcdefghijklmnopqrstuvwxyzABCDEFG";

}  // namespace boot_test
