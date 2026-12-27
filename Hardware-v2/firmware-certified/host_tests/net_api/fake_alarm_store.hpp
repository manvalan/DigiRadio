// uses-cert: stamp-file GOLD 3149-2B0F-CC57-D370
/// @file
/// Alarm store over a table in memory, whose save can be made to fail.
#pragma once

#include <cstddef>
#include <expected>
#include <functional>
#include <optional>
#include <span>
#include <utility>

#include "svc/alarm_store_port.hpp"

namespace api_test {

/// Keeps the table in RAM; only replaceAll changes it.
// uses-cert: stamp GOLD 2C36-8A8D-E3C5-AC1A
class FakeAlarmStore final : public svc::IAlarmStore {
public:
    /// The table snapshot() answers.
    svc::AlarmSchedule table;
    /// Failure every save answers, when set; the table then stays.
    std::optional<svc::AlarmStoreError> failure;
    /// Saves asked so far.
    std::size_t writes = 0;
    /// Runs once after the next snapshot was copied, as another task
    /// would between two reads of the route.
    mutable std::function<void()> afterSnapshot;
    /// Runs at the start of every save, as a slow flash would.
    std::function<void()> duringSave;

    /// Nothing to read.
    // uses-cert: stamp GOLD F37B-8885-D931-17C3
    [[nodiscard]] std::expected<void, svc::AlarmStoreError> load() override
    {
        return {};
    }

    /// Always the saved table.
    // uses-cert: stamp GOLD 245E-07EC-0859-544D
    [[nodiscard]] svc::AlarmStoreCondition condition() const override
    {
        return svc::AlarmStoreCondition::Loaded;
    }

    /// The table.
    // uses-cert: stamp GOLD 0FEB-F7B6-33C7-A402
    [[nodiscard]] svc::AlarmSchedule snapshot() const override
    {
        svc::AlarmSchedule copy = table;
        if (afterSnapshot) {
            std::exchange(afterSnapshot, {})();
        }
        return copy;
    }

    /// Not used by the route.
    // uses-cert: stamp GOLD E982-0A5C-B7A5-595F
    [[nodiscard]] std::expected<void, svc::AlarmStoreError> add(
        const svc::Alarm& /*alarm*/) override
    {
        return refused();
    }

    /// Not used by the route.
    // uses-cert: stamp GOLD 217E-6154-CAE9-E994
    [[nodiscard]] std::expected<void, svc::AlarmStoreError> remove(
        svc::AlarmId /*id*/) override
    {
        return refused();
    }

    /// Not used by the route.
    // uses-cert: stamp GOLD C4C5-EEF8-2343-43BA
    [[nodiscard]] std::expected<void, svc::AlarmStoreError> replace(
        svc::AlarmId /*id*/, const svc::Alarm& /*alarm*/) override
    {
        return refused();
    }

    /// Counts the save and, unless it fails, takes the alarms.
    // uses-cert: stamp GOLD C52A-7787-F3F2-02ED
    [[nodiscard]] std::expected<void, svc::AlarmStoreError> replaceAll(
        std::span<const svc::Alarm> alarms) override
    {
        if (duringSave) {
            duringSave();
        }
        ++writes;
        if (failure) {
            return std::unexpected(*failure);
        }
        const auto next = table.replaceAll(alarms);
        if (!next) {
            return std::unexpected(svc::AlarmStoreError::Full);
        }
        table = *next;
        return {};
    }

    /// Not used by the route.
    // uses-cert: stamp GOLD F13E-DAC3-6ACE-4B86
    [[nodiscard]] std::expected<void, svc::AlarmStoreError> resetUnreadable(
        svc::AlarmsResetConfirmation /*confirmation*/) override
    {
        return refused();
    }

private:
    /// What the changes the route never asks answer, so that a call made by
    /// mistake fails the test.
    // uses-cert: stamp GOLD CD61-4F57-D421-4CEF
    static std::expected<void, svc::AlarmStoreError> refused()
    {
        return std::unexpected(svc::AlarmStoreError::NotFound);
    }
};

}  // namespace api_test
