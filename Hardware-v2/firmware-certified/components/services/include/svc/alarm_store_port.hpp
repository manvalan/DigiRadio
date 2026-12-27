// uses-cert: stamp-file GOLD B8A9-AE74-4BD2-9F26
/// @file
/// Port to the saved table of alarms.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <string_view>

#include "svc/alarm_schedule.hpp"
#include "svc/alarm_store_error.hpp"

namespace svc {

/// What is known of the saved alarms.
enum class AlarmStoreCondition : std::uint8_t {
    /// Not read yet, or the read failed: a later load may succeed.
    NotLoaded,
    /// The table in memory is the saved one.
    Loaded,
    /// The saved bytes are damaged or of an unknown version.
    Unreadable,
};

/// Proof that the reset of the alarms was asked for on purpose.
// uses-cert: stamp GOLD 434E-F243-F6EE-B777
class AlarmsResetConfirmation {
public:
    /// A confirmation when the text is kAlarmsResetConfirmation, or
    /// NotConfirmed.
    [[nodiscard]] static std::expected<AlarmsResetConfirmation,
                                       AlarmStoreError>
    create(std::string_view text);

private:
    AlarmsResetConfirmation() = default;
};

/// The saved alarms. Any task may call it; a change that returns success is
/// durable. Unless the table is Loaded every change is refused.
// uses-cert: stamp GOLD 279F-0F38-5F22-60A2
class IAlarmStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IAlarmStore() = default;

    /// Takes the saved table.
    [[nodiscard]] virtual std::expected<void, AlarmStoreError> load() = 0;

    /// What is known of the saved table.
    [[nodiscard]] virtual AlarmStoreCondition condition() const = 0;

    /// A copy of the table; empty unless it is Loaded.
    [[nodiscard]] virtual AlarmSchedule snapshot() const = 0;

    /// Appends an alarm, with the identity snapshot().nextId() told.
    [[nodiscard]] virtual std::expected<void, AlarmStoreError> add(
        const Alarm& alarm) = 0;

    /// Deletes the alarm with this identity.
    [[nodiscard]] virtual std::expected<void, AlarmStoreError> remove(
        AlarmId id) = 0;

    /// Puts an alarm in place of the one with this identity.
    [[nodiscard]] virtual std::expected<void, AlarmStoreError> replace(
        AlarmId id, const Alarm& alarm) = 0;

    /// Puts these alarms in place of the table, in one write; see
    /// AlarmSchedule::replaceAll for the identities.
    [[nodiscard]] virtual std::expected<void, AlarmStoreError> replaceAll(
        std::span<const Alarm> alarms) = 0;

    /// Replaces an Unreadable table with an empty one; in any other
    /// condition it is NotUnreadable and writes nothing.
    [[nodiscard]] virtual std::expected<void, AlarmStoreError>
    resetUnreadable(AlarmsResetConfirmation confirmation) = 0;
};

}  // namespace svc
