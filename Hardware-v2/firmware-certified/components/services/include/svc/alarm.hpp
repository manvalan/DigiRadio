// uses-cert: stamp-file GOLD 4683-EEC1-C8B0-B207
/// @file
/// One alarm: what it does, when and how it sounds.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "svc/alarm_constants.hpp"
#include "svc/local_time.hpp"
#include "svc/playback_constants.hpp"
#include "svc/station.hpp"

namespace svc {

/// Why an alarm was refused.
enum class AlarmError : std::uint8_t {
    BadHour,
    BadMinute,
    BadDays,
    MissingStation,
    BadStation,
    BadVolume,
    BadDuration,
    BadFadeIn
};

/// What the alarm does when it fires.
enum class AlarmAction : std::uint8_t { TurnOn, TurnOff };

/// Whether the alarm may fire.
enum class AlarmState : std::uint8_t { Enabled, Disabled };

/// When an alarm fires, in local time.
// uses-cert: stamp GOLD 2E8F-2CEB-7922-CC56
struct AlarmTime {
    /// 0 to kMaxAlarmHour.
    int hour{0};
    /// 0 to kMaxAlarmMinute.
    int minute{0};
    /// Weekdays: bit 0 is Monday, bit 6 is Sunday; at least one.
    int daysMask{kAllWeekdaysMask};
};

/// How an alarm sounds once it has turned the radio on.
// uses-cert: stamp GOLD 26C0-D09D-6AD4-1C13
struct AlarmSound {
    /// Volume reached by the fade-in.
    int volumeDb{kDefaultVolumeDb};
    /// Minutes until standby; 0 keeps the radio on.
    int durationMinutes{0};
    /// Seconds of the fade-in; 0 starts at the volume.
    int fadeInSeconds{kDefaultAlarmFadeInSeconds};
};

/// The values asked for an alarm, not yet checked.
// uses-cert: stamp GOLD 9706-94F9-5840-269F
struct AlarmSpec {
    /// Turn the radio on or off.
    AlarmAction action{AlarmAction::TurnOn};
    /// A disabled alarm never fires.
    AlarmState state{AlarmState::Enabled};
    /// When it fires.
    AlarmTime time{};
    /// What to tune; TurnOn needs it.
    std::optional<TuneTarget> station{};
    /// Volume, duration and fade-in.
    AlarmSound sound{};
};

/// An alarm that is valid by construction.
// uses-cert: stamp GOLD 864B-BEF3-7D69-DAB0
class Alarm {
public:
    /// The alarm, or the first value that is outside its limits.
    [[nodiscard]] static std::expected<Alarm, AlarmError> create(
        const AlarmSpec& spec);

    /// The checked values.
    [[nodiscard]] const AlarmSpec& spec() const noexcept;

    /// Minutes from now until it fires, 0 in its own minute; none when it
    /// is disabled. Never a week or more.
    [[nodiscard]] std::optional<std::uint32_t> minutesFrom(
        LocalTime now) const noexcept;

private:
    explicit Alarm(const AlarmSpec& spec);

    AlarmSpec spec_;
};

}  // namespace svc
