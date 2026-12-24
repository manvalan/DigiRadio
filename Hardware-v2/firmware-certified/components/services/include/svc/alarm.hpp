// uses-cert: stamp-file GOLD 8B80-11D0-9728-232D
/// @file
/// One alarm: what it does, when and how it sounds.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "svc/alarm_types.hpp"
#include "svc/local_time.hpp"
#include "svc/station.hpp"

namespace svc {

/// What the alarm does when it fires.
enum class AlarmAction : std::uint8_t { TurnOn, TurnOff };

/// Whether the alarm may fire.
enum class AlarmState : std::uint8_t { Enabled, Disabled };

/// The values asked for an alarm, not yet checked.
// uses-cert: stamp GOLD D1C5-3AE0-6F9D-14FA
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
// uses-cert: stamp GOLD 0C9F-F365-F6AB-391F
class Alarm {
public:
    /// The alarm, or the first value that is outside its limits.
    [[nodiscard]] static std::expected<Alarm, AlarmError> create(
        const AlarmSpec& spec);

    /// The checked values.
    [[nodiscard]] const AlarmSpec& spec() const noexcept;

    /// Time from now until it fires, 0 in its own minute; none when it is
    /// disabled. Never a week or more.
    [[nodiscard]] std::optional<core::Delay<core::s>> timeUntil(
        LocalTime now) const noexcept;

private:
    explicit Alarm(const AlarmSpec& spec);

    AlarmSpec spec_;
};

}  // namespace svc
