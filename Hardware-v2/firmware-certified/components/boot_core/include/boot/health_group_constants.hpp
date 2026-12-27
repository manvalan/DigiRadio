// uses-cert: stamp-file GOLD 2C40-8827-A34A-4595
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

/// Share of the part "sound": its longest value is about 68 bytes.
constexpr std::size_t kSoundPartBytes = 80;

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

/// Share of the part "xtal" of "radio_extra": its longest member is 104
/// bytes.
constexpr std::size_t kXtalPartBytes = 110;

/// Share of the part "slides" of "radio_extra": its longest member is 67
/// bytes.
constexpr std::size_t kSlidesPartBytes = 70;

/// Shares of the planned parts. A part with another name gets an equal
/// share of its group.
constexpr auto kHealthPartQuotas = std::to_array<HealthPartQuota>({
    {"stations", kStationsPartBytes},
    {"playback", kPlaybackPartBytes},
    {"source", kSourcePartBytes},
    {"sound", kSoundPartBytes},
    {"sleep", kSleepPartBytes},
    {"clock", kClockPartBytes},
    {"alarms", kAlarmsPartBytes},
    {"profiles", kProfilesPartBytes},
    {"i2s", kI2sPartBytes},
    {"web_radio", kWebRadioPartBytes},
    {"phone_audio", kPhoneAudioPartBytes},
    {"store", kStorePartBytes},
    {"xtal", kXtalPartBytes},
    {"slides", kSlidesPartBytes},
});

// The group "services" must fit in one section: the shares of its seven
// parts, a comma between two parts and the two braces. "profiles" does not
// fit as an eighth part (plan of the alarms, note on the group).
static_assert(kStationsPartBytes + kPlaybackPartBytes + kSourcePartBytes +
                  kSoundPartBytes + kClockPartBytes + kSleepPartBytes +
                  kAlarmsPartBytes + kMaxHealthParts - 1 + 2 <=
              kMaxHealthSectionBytes);
static_assert(kI2sPartBytes + kWebRadioPartBytes + kPhoneAudioPartBytes +
                  2 + 2 <=
              kMaxHealthSectionBytes);

// The group "radio_extra" must fit in one section: its three parts, the two
// commas and the two braces. At their longest the three take 440 bytes and
// leave 72; after their shares (454) 58 are left. Both are less than "rds"
// (80 at its longest) or "scan" (77) takes alone: those two do not fit.
static_assert(kStorePartBytes + kXtalPartBytes + kSlidesPartBytes + 2 +
                  2 <=
              kMaxHealthSectionBytes);

}  // namespace boot
