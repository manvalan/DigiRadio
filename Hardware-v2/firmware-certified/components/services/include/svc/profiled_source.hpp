// uses-cert: stamp-file GOLD 9996-83A4-986B-9282
/// @file
/// The sources that have a sound profile of their own.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "svc/audio_source.hpp"

namespace svc {

/// Key of a profile. The order is the one of the stored records, so it is
/// fixed: a new source goes at the end.
enum class ProfiledSource : std::uint8_t { Fm, Dab, Bluetooth, Esp32 };

/// Every key, in the order of the stored records.
constexpr std::array<ProfiledSource, 4> kProfiledSources{
    ProfiledSource::Fm, ProfiledSource::Dab, ProfiledSource::Bluetooth,
    ProfiledSource::Esp32};

/// The profile of the source, or none: the beep is made inside the DSP and
/// has no profile.
[[nodiscard]] std::optional<ProfiledSource> profiledSource(
    AudioSource source) noexcept;

}  // namespace svc
