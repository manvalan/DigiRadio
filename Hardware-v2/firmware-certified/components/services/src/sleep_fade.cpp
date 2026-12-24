// uses-cert: stamp-file GOLD FFE2-9E2D-9DE3-EE95
/// @file
/// The level of the fade out.

#include "svc/sleep_fade.hpp"

namespace svc {

// uses-cert: stamp GOLD 3B9A-FA1B-22C3-94C9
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
