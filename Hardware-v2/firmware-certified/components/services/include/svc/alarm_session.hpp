// uses-cert: stamp-file GOLD 5EDD-0C90-FBCA-D86C
/// @file
/// An alarm that rings: the fade-in and the time it lasts.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "core/units.hpp"
#include "svc/alarm_types.hpp"

namespace svc {

/// What plays for the alarm.
enum class AlarmVoice : std::uint8_t { Station, Beep };

/// What to do in one round of a ringing alarm.
enum class SessionAction : std::uint8_t { Nothing, SetVolume, Finished };

/// The action of a round.
// uses-cert: stamp GOLD 3CCD-827A-94DB-B7C7
struct SessionStep {
    SessionAction action{SessionAction::Nothing};
    /// The volume to set, meaningful with SetVolume only.
    core::VolumeLevel level{kDefaultVolume};
};

/// The ramp and the duration of one ringing alarm, both counted from the
/// moment the sound starts. A duration of 0 keeps a station on; the beep
/// then stops after kAlarmBeepMaxDuration.
// uses-cert: stamp GOLD 9D68-6DC0-72FD-1E2D
class AlarmSession final {
public:
    /// The session of that sound, the sound starting now.
    AlarmSession(const AlarmSound& sound, AlarmVoice voice,
                 core::Instant<core::ms> startedAt) noexcept;

    /// What is left to do now. Changes nothing.
    [[nodiscard]] SessionStep advance(
        core::Instant<core::ms> now) const noexcept;

    /// Whether the volume of the alarm was set: the ramp is over.
    [[nodiscard]] bool arrived() const noexcept;

    /// The volume was set; until then the same step is proposed again.
    void confirm(core::VolumeLevel level) noexcept;

private:
    /// Whether it has rung as long as it lasts.
    [[nodiscard]] bool over(core::Instant<core::ms> now) const noexcept;

    core::VolumeLevel target_;
    FadeIn fade_;
    core::Instant<core::ms> startedAt_;
    /// How long it rings; none for a station that stays on.
    std::optional<core::Delay<core::ms>> length_;
    std::optional<core::VolumeLevel> sent_{};
};

}  // namespace svc
