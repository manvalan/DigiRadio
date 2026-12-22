// uses-cert: stamp-file GOLD EB89-54E7-1F2C-CF7F
/// @file
/// The level of the fade out.

#include "svc/sleep_fade.hpp"

namespace svc {

// uses-cert: stamp GOLD 403B-DC03-86E9-30D7
core::VolumeLevel fadedVolume(core::VolumeLevel user,
                              FadeProgress progress) noexcept
{
    const auto from = user.value().value();
    const auto span = kSleepSilence.value().value() - from;
    const auto faded = from + span * progress.value().value() /
                                  core::PercentRange::kMax.value();
    // Between the chosen volume and silence, so always a volume level.
    return core::VolumeLevel::make(core::Level<core::ddB>{faded})
        .value_or(kSleepSilence);
}

}  // namespace svc
