// uses-cert: stamp-file GOLD 87C0-D6E0-6618-981A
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
// uses-cert: stamp GOLD 1916-4D1F-5448-925B
struct AlarmTime {
    int hour{0};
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
// uses-cert: stamp GOLD A51D-8012-7DE1-003E
struct AlarmSpec {
    AlarmAction action{AlarmAction::TurnOn};
    AlarmState state{AlarmState::Enabled};
    AlarmTime time{};
    /// What to tune; TurnOn needs it.
    std::optional<TuneTarget> station{};
    AlarmSound sound{};
};

/// An alarm that is valid by construction.
// uses-cert: stamp GOLD 2884-F763-C59A-8D05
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
