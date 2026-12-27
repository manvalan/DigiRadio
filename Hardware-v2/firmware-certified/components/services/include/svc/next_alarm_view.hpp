// uses-cert: stamp-file GOLD EE6D-FAD7-FED6-2EF8
/// @file
/// How long until the next alarm that powers the radio on, for the long
/// press that puts the radio to sleep (tasto-lungo-sonno.md, 3.8).
#pragma once

#include <optional>

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "core/units.hpp"
#include "svc/alarm_schedule.hpp"

namespace svc {

/// Tells how long until the next alarm that powers the radio on. Changes
/// nothing; any task may ask.
// uses-cert: stamp GOLD 7A90-BFE4-EDAF-90DA
class INextAlarmView {
public:
    /// Lets the concrete view release its resources.
    virtual ~INextAlarmView() = default;

    /// The time from the instant until the next enabled alarm that turns
    /// the radio on, 0 in its own minute; none without such an alarm or
    /// without a valid time.
    [[nodiscard]] virtual std::optional<core::Delay<core::s>> nextIn(
        core::Instant<core::ms> at) const = 0;
};

/// The soonest enabled alarm of the table that turns the radio on, from
/// that local time: an alarm that turns it off never needs to wake it.
[[nodiscard]] std::optional<core::Delay<core::s>> nextPowerOnIn(
    const AlarmSchedule& schedule, LocalTime now) noexcept;

/// The view while no alarm is composed: there is never a next alarm.
// uses-cert: stamp GOLD C1CE-4E3E-576E-F676
class NoAlarmsView final : public INextAlarmView {
public:
    /// Always none.
    [[nodiscard]] std::optional<core::Delay<core::s>> nextIn(
        core::Instant<core::ms> at) const override;
};

}  // namespace svc
