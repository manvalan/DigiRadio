// uses-cert: stamp-file GOLD 40E4-C454-67E5-C05F
/// @file
/// Limits of a health section composed of parts, and the share of each part.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "boot/health_section_constants.hpp"

namespace boot {

/// Most parts one grouped section takes.
constexpr std::size_t kMaxHealthParts = 7;

/// Bytes a grouped section may spend on the member of one of its parts:
/// quoted name, colon and value.
// uses-cert: stamp GOLD 81C9-99F8-B290-D444
struct HealthPartQuota {
    std::string_view name;
    std::size_t bytes;
};

/// Share of the part "stations".
constexpr std::size_t kStationsPartBytes = 70;

/// Share of the part "playback".
constexpr std::size_t kPlaybackPartBytes = 80;

/// Share of the part "source".
constexpr std::size_t kSourcePartBytes = 70;

/// Share of the part "sleep".
constexpr std::size_t kSleepPartBytes = 50;

/// Share of the part "clock".
constexpr std::size_t kClockPartBytes = 70;

/// Share of the part "alarms".
constexpr std::size_t kAlarmsPartBytes = 80;

/// Share of the part "profiles".
constexpr std::size_t kProfilesPartBytes = 80;

/// Share of the part "i2s".
constexpr std::size_t kI2sPartBytes = 180;

/// Share of the part "web_radio".
constexpr std::size_t kWebRadioPartBytes = 180;

/// Share of the part "phone_audio".
constexpr std::size_t kPhoneAudioPartBytes = 140;

/// Share of the part "store" of "radio_extra": its longest member, a store
/// with a bad CRC, the internal copy with its reason, the outcome of the
/// copy and three images of the largest size, is 265 bytes.
constexpr std::size_t kStorePartBytes = 270;

/// Share of the part "scan" of "radio_extra": its longest member, every
/// number at the most digits and a fault with the longest error, is 160
/// bytes.
constexpr std::size_t kScanPartBytes = 170;

/// Shares of the planned parts. A part with another name gets an equal
/// share of its group.
constexpr auto kHealthPartQuotas = std::to_array<HealthPartQuota>({
    {"stations", kStationsPartBytes},
    {"playback", kPlaybackPartBytes},
    {"source", kSourcePartBytes},
    {"sleep", kSleepPartBytes},
    {"clock", kClockPartBytes},
    {"alarms", kAlarmsPartBytes},
    {"profiles", kProfilesPartBytes},
    {"i2s", kI2sPartBytes},
    {"web_radio", kWebRadioPartBytes},
    {"phone_audio", kPhoneAudioPartBytes},
    {"store", kStorePartBytes},
    {"scan", kScanPartBytes},
});

// The planned groups must fit in one section: the shares, a comma between
// two parts and the two braces.
static_assert(kStationsPartBytes + kPlaybackPartBytes + kSourcePartBytes +
                  kSleepPartBytes + kClockPartBytes + kAlarmsPartBytes +
                  kProfilesPartBytes + kMaxHealthParts - 1 + 2 <=
              kMaxHealthSectionBytes);
static_assert(kI2sPartBytes + kWebRadioPartBytes + kPhoneAudioPartBytes +
                  2 + 2 <=
              kMaxHealthSectionBytes);

// The group "radio_extra" must fit in one section: its two parts, the
// comma and the two braces. The crystal (104 bytes at its longest) stays in
// the radio object: with it the three parts would take 533 bytes.
static_assert(kStorePartBytes + kScanPartBytes + 1 + 2 <=
              kMaxHealthSectionBytes);

}  // namespace boot
