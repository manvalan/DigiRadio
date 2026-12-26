// uses-cert: stamp-file GOLD 4803-89DA-9230-22CA
/// @file
/// Loading and saving of the alarms.

#include "svc/alarm_store.hpp"

#include <expected>
#include <mutex>
#include <string_view>
#include <utility>

#include "svc/alarm_schedule_codec.hpp"

namespace svc {

namespace {

/// Why a table that is not Loaded refuses a change.
// uses-cert: stamp GOLD 331F-28EB-6AAC-B36F
AlarmStoreError refusalOf(AlarmStoreCondition condition)
{
    return condition == AlarmStoreCondition::Unreadable
               ? AlarmStoreError::Unreadable
               : AlarmStoreError::NotLoaded;
}

/// The store error of an edit the table refused.
// uses-cert: stamp GOLD E7F4-B8D7-8ED9-EE6A
AlarmStoreError editError(AlarmScheduleError error)
{
    return error == AlarmScheduleError::Full ? AlarmStoreError::Full
                                             : AlarmStoreError::NotFound;
}

/// The table saved under the key of the alarms, or why there is none to use.
// uses-cert: stamp GOLD 36CA-26A9-3385-6037
std::expected<AlarmSchedule, AlarmStoreError> savedTable(
    const IKeyValueStore& store)
{
    const auto stored = store.read(StoreKey::Alarms);
    if (!stored) {
        // A value too long for the store never becomes readable by retrying.
        return std::unexpected(stored.error() == StoreError::TooLarge
                                   ? AlarmStoreError::Unreadable
                                   : AlarmStoreError::ReadFailed);
    }
    if (!stored->has_value()) {
        return AlarmSchedule{};
    }
    const auto decoded = AlarmScheduleCodec::decode(**stored);
    if (!decoded) {
        return std::unexpected(AlarmStoreError::Unreadable);
    }
    return *decoded;
}

}  // namespace

std::expected<AlarmsResetConfirmation, AlarmStoreError>
// uses-cert: stamp GOLD D7AA-7F00-4C2D-0219
AlarmsResetConfirmation::create(std::string_view text)
{
    if (text != kAlarmsResetConfirmation) {
        return std::unexpected(AlarmStoreError::NotConfirmed);
    }
    return AlarmsResetConfirmation{};
}

// uses-cert: stamp GOLD 5525-F36E-EB57-B179
AlarmStore::AlarmStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD DB42-0EF7-2B2B-B71D
std::expected<void, AlarmStoreError> AlarmStore::load()
{
    const std::lock_guard lock(mutex_);
    const auto saved = savedTable(store_);
    schedule_ = saved.value_or(AlarmSchedule{});
    if (saved) {
        condition_ = AlarmStoreCondition::Loaded;
        return {};
    }
    condition_ = saved.error() == AlarmStoreError::Unreadable
                     ? AlarmStoreCondition::Unreadable
                     : AlarmStoreCondition::NotLoaded;
    return std::unexpected(saved.error());
}

// uses-cert: stamp GOLD E50A-0D62-520E-C5D1
AlarmStoreCondition AlarmStore::condition() const
{
    const std::lock_guard lock(mutex_);
    return condition_;
}

// uses-cert: stamp GOLD 3FEB-95AB-DE50-C8D2
AlarmSchedule AlarmStore::snapshot() const
{
    const std::lock_guard lock(mutex_);
    return schedule_;
}

// uses-cert: stamp GOLD 4EB5-C26D-1885-0303
std::expected<void, AlarmStoreError> AlarmStore::add(const Alarm& alarm)
{
    return change([&alarm](AlarmSchedule& next) { return next.add(alarm); });
}

// uses-cert: stamp GOLD 83E3-C739-5F39-B17A
std::expected<void, AlarmStoreError> AlarmStore::remove(AlarmId id)
{
    return change([id](AlarmSchedule& next) { return next.remove(id); });
}

// uses-cert: stamp GOLD 66F2-6EAE-E9D6-E37F
std::expected<void, AlarmStoreError> AlarmStore::replace(AlarmId id,
                                                         const Alarm& alarm)
{
    return change([id, &alarm](AlarmSchedule& next) {
        return next.replace(id, alarm);
    });
}

// uses-cert: stamp GOLD 6202-437D-1439-CB66
std::expected<void, AlarmStoreError> AlarmStore::resetUnreadable(
    AlarmsResetConfirmation /*confirmation*/)
{
    const std::lock_guard lock(mutex_);
    if (condition_ != AlarmStoreCondition::Unreadable) {
        return std::unexpected(AlarmStoreError::NotUnreadable);
    }
    const auto written = commit(AlarmSchedule{});
    if (written) {
        condition_ = AlarmStoreCondition::Loaded;
    }
    return written;
}

template <typename Edit>
// uses-cert: stamp GOLD C049-AFC2-37DA-02E0
std::expected<void, AlarmStoreError> AlarmStore::change(Edit edit)
{
    const std::lock_guard lock(mutex_);
    if (condition_ != AlarmStoreCondition::Loaded) {
        return std::unexpected(refusalOf(condition_));
    }
    AlarmSchedule next = schedule_;
    if (const auto edited = edit(next); !edited) {
        return std::unexpected(editError(edited.error()));
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD ADB6-7B5B-7E66-5C9C
std::expected<void, AlarmStoreError> AlarmStore::commit(AlarmSchedule next)
{
    if (!store_.write(StoreKey::Alarms, AlarmScheduleCodec::encode(next))) {
        return std::unexpected(AlarmStoreError::PersistFailed);
    }
    schedule_ = std::move(next);
    return {};
}

}  // namespace svc
