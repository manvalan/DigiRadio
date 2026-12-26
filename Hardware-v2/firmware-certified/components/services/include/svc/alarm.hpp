// uses-cert: stamp-file GOLD 4ABB-2F34-0622-2DE1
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

/// Whether an alarm is set for a weekday.
enum class AlarmOccursOn : std::uint8_t { Yes, No };

/// The values asked for an alarm, not yet checked.
// uses-cert: stamp GOLD 3FD1-724D-AC2F-CBBF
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

    /// Equal when every value is equal.
    [[nodiscard]] bool operator==(const AlarmSpec&) const = default;
};

/// An alarm that is valid by construction.
// uses-cert: stamp GOLD 1811-F1DB-27FF-D91F
class Alarm {
public:
    /// The alarm, or the first value that is outside its limits.
    [[nodiscard]] static std::expected<Alarm, AlarmError> create(
        const AlarmSpec& spec);

    /// Two alarms are the same when all their values are.
    [[nodiscard]] bool operator==(const Alarm&) const = default;

    /// The checked values.
    [[nodiscard]] const AlarmSpec& spec() const noexcept;

    /// Whether that weekday is one of its days, enabled or not.
    [[nodiscard]] AlarmOccursOn occursOn(Weekday day) const noexcept;

    /// Time from now until it fires, 0 in its own minute; none when it is
    /// disabled. Never a week or more.
    [[nodiscard]] std::optional<core::Delay<core::s>> timeUntil(
        LocalTime now) const noexcept;

private:
    explicit Alarm(const AlarmSpec& spec);

    AlarmSpec spec_;
};

}  // namespace svc
