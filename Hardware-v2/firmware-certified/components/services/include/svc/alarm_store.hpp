// uses-cert: stamp-file GOLD ACCA-0EBC-9572-F6D2
/// @file
/// The table of alarms, kept in the key-value store.
#pragma once

#include <expected>
#include <mutex>

#include "svc/alarm_store_port.hpp"
#include "svc/key_value_store.hpp"

namespace svc {

/// Table in RAM, backed by the stored blob. Saved bytes that could not be
/// read are never written over, save by an explicit reset.
// uses-cert: stamp GOLD 6925-C6D6-6A83-B50A
class AlarmStore final : public IAlarmStore {
public:
    /// Empty and refusing changes until load() succeeds. The store must
    /// outlive the alarms.
    explicit AlarmStore(IKeyValueStore& store);

    /// Takes the saved table; a missing one is empty. ReadFailed leaves it
    /// NotLoaded, Unreadable marks it so. Never writes.
    [[nodiscard]] std::expected<void, AlarmStoreError> load() override;

    /// What the last load() or reset left.
    [[nodiscard]] AlarmStoreCondition condition() const override;

    /// A copy of the table.
    [[nodiscard]] AlarmSchedule snapshot() const override;

    /// Appends an alarm and saves the table.
    [[nodiscard]] std::expected<void, AlarmStoreError> add(
        const Alarm& alarm) override;

    /// Deletes an alarm and saves the table.
    [[nodiscard]] std::expected<void, AlarmStoreError> remove(
        AlarmId id) override;

    /// Changes an alarm and saves the table.
    [[nodiscard]] std::expected<void, AlarmStoreError> replace(
        AlarmId id, const Alarm& alarm) override;

    /// Writes an empty table over an Unreadable one; only its own key.
    [[nodiscard]] std::expected<void, AlarmStoreError> resetUnreadable(
        AlarmsResetConfirmation confirmation) override;

private:
    /// Applies the edit to a copy of a Loaded table and commits the copy.
    template <typename Edit>
    [[nodiscard]] std::expected<void, AlarmStoreError> change(Edit edit);

    /// Writes the table and only then makes it the current one.
    [[nodiscard]] std::expected<void, AlarmStoreError> commit(
        AlarmSchedule next);

    IKeyValueStore& store_;
    AlarmSchedule schedule_;
    AlarmStoreCondition condition_{AlarmStoreCondition::NotLoaded};
    mutable std::mutex mutex_;
};

}  // namespace svc
