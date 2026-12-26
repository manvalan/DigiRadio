// uses-cert: stamp-file GOLD A15E-8545-1F11-FC89
/// @file
/// Loading and saving of the alarms.

#include "svc/alarm_store.hpp"

#include <expected>
#include <mutex>
#include <span>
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

// uses-cert: stamp GOLD 0438-A440-7DE5-1E00
AlarmStore::AlarmStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 7C31-336E-7D07-9C74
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

// uses-cert: stamp GOLD 942C-7516-E65E-FA77
AlarmStoreCondition AlarmStore::condition() const
{
    const std::lock_guard lock(mutex_);
    return condition_;
}

// uses-cert: stamp GOLD F0E1-9CEA-115F-67B4
AlarmSchedule AlarmStore::snapshot() const
{
    const std::lock_guard lock(mutex_);
    return schedule_;
}

// uses-cert: stamp GOLD 664D-37FA-C948-9FCE
std::expected<void, AlarmStoreError> AlarmStore::add(const Alarm& alarm)
{
    return change([&alarm](AlarmSchedule& next) { return next.add(alarm); });
}

// uses-cert: stamp GOLD 9234-7F92-4F1B-8672
std::expected<void, AlarmStoreError> AlarmStore::remove(AlarmId id)
{
    return change([id](AlarmSchedule& next) { return next.remove(id); });
}

// uses-cert: stamp GOLD 867F-A59F-7498-2330
std::expected<void, AlarmStoreError> AlarmStore::replace(AlarmId id,
                                                         const Alarm& alarm)
{
    return change([id, &alarm](AlarmSchedule& next) {
        return next.replace(id, alarm);
    });
}

// uses-cert: stamp GOLD 0A45-9653-AF3A-5B87
std::expected<void, AlarmStoreError> AlarmStore::replaceAll(
    std::span<const Alarm> alarms)
{
    return change([alarms](AlarmSchedule& next) {
        return next.replaceAll(alarms).transform(
            [&next](const AlarmSchedule& table) { next = table; });
    });
}

// uses-cert: stamp GOLD ED3F-5471-55AA-9033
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
// uses-cert: stamp GOLD ACDE-5697-81F9-786C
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

// uses-cert: stamp GOLD 545D-BFAD-845A-C529
std::expected<void, AlarmStoreError> AlarmStore::commit(AlarmSchedule next)
{
    if (!store_.write(StoreKey::Alarms, AlarmScheduleCodec::encode(next))) {
        return std::unexpected(AlarmStoreError::PersistFailed);
    }
    schedule_ = std::move(next);
    return {};
}

}  // namespace svc
