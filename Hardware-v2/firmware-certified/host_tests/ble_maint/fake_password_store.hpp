// uses-cert: stamp-file GOLD 7FC8-CE95-97FD-C023
/// @file
/// Fakes of the password store and of the clock, shared by the tests of the
/// maintenance link. The store keeps its counters in an external log.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>

#include "ble_maint/password_store.hpp"
#include "boot/clock.hpp"

namespace ble_maint_test {

/// What the fake store saw: how many loads and saves were asked for. It
/// lives outside the fake so that the fake's query has no state of its own.
// uses-cert: stamp GOLD 7ACB-1CEF-7681-A581
struct StoreLog {
    /// Loads asked for so far.
    std::size_t loads = 0;
    /// Saves that succeeded so far.
    std::size_t saves = 0;
};

/// Store that holds one record in memory and fails on demand. A failed save
/// leaves the old record, as the real store does.
// uses-cert: stamp GOLD E365-8684-9F12-D058
class FakePasswordStore final : public ble_maint::IPasswordStore {
public:
    /// Writes its counters in the given log, which must outlive the fake.
    // uses-cert: stamp GOLD 4100-B6B6-CC59-F5FA
    explicit FakePasswordStore(StoreLog& log) : log_(log) {}

    /// Holds the record as if it had been saved before.
    // uses-cert: stamp GOLD BE45-7623-B611-897C
    void hold(const ble_maint::PasswordRecord& record)
    {
        record_ = record;
    }

    /// Makes every later load fail with the error.
    // uses-cert: stamp GOLD 9D64-A837-1B0B-1DB9
    void failLoadWith(ble_maint::StoreError error) { loadFailure_ = error; }

    /// Makes every later save fail with the error.
    // uses-cert: stamp GOLD 1327-27B5-C017-F803
    void failSaveWith(ble_maint::StoreError error) { saveFailure_ = error; }

    /// The record the store holds now.
    // uses-cert: stamp GOLD A2C3-DA2C-C503-C278
    const std::optional<ble_maint::PasswordRecord>& held() const
    {
        return record_;
    }

    /// The held record, or the failure asked for.
    std::expected<std::optional<ble_maint::PasswordRecord>,
                  ble_maint::StoreError>
    // uses-cert: stamp GOLD 15F7-2224-17B0-5389
    load() const override
    {
        ++log_.loads;
        if (loadFailure_) {
            return std::unexpected(*loadFailure_);
        }
        return record_;
    }

    /// Replaces the held record, or fails and keeps the old one.
    // uses-cert: stamp GOLD 9406-35C3-C5A6-160D
    std::expected<void, ble_maint::StoreError> save(
        const ble_maint::PasswordRecord& record) override
    {
        if (saveFailure_) {
            return std::unexpected(*saveFailure_);
        }
        ++log_.saves;
        record_ = record;
        return {};
    }

private:
    StoreLog& log_;
    std::optional<ble_maint::PasswordRecord> record_;
    std::optional<ble_maint::StoreError> loadFailure_;
    std::optional<ble_maint::StoreError> saveFailure_;
};

/// Clock whose reading the test sets.
// uses-cert: stamp GOLD 8CAF-4B02-5135-4CA2
class FakeClock final : public boot::IClock {
public:
    /// Sets the milliseconds that the next reads give.
    // uses-cert: stamp GOLD F295-7C56-FE39-6D31
    void setMs(std::uint32_t nowMs) { nowMs_ = nowMs; }

    /// The milliseconds set last, zero at the start.
    // uses-cert: stamp GOLD A977-773D-FA06-0B94
    std::uint32_t nowMs() const override { return nowMs_; }

private:
    std::uint32_t nowMs_ = 0;
};

}  // namespace ble_maint_test
