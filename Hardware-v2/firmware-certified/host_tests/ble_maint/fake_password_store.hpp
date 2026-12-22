// uses-cert: stamp-file GOLD 15EC-4776-D340-3BE8
/// @file
/// Fakes of the password store and of the clock, shared by the tests of the
/// maintenance link. The store keeps its counters in an external log.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>

#include "ble_maint/password_store.hpp"
#include "boot/reset_history.hpp"
#include "core/monotonic_clock.hpp"
#include "../instant_at.hpp"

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
// uses-cert: stamp GOLD C236-77A2-74BA-0A7D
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

    /// Forgets the held record, as if it had been deleted.
    // uses-cert: stamp GOLD 7D8B-4C07-9F25-E57A
    void forget() { record_.reset(); }

    /// Makes the later loads work again.
    // uses-cert: stamp GOLD 277B-5B38-115C-190F
    void loadWorks() { loadFailure_.reset(); }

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
// uses-cert: stamp GOLD 8CF0-2FDE-65FC-8141
class FakeClock final : public core::IMonotonicClock {
public:
    /// Sets the uptime that the next reads give.
    // uses-cert: stamp GOLD 2D2D-3953-F6BA-A144
    void setUptime(core::Delay<core::ms> uptime) { uptime_ = uptime; }

    /// The instant set last, the boot at the start.
    // uses-cert: stamp GOLD 4E8E-4C0A-3B6D-0156
    core::Instant<core::ms> now() const override
    {
        return test_time::at(uptime_);
    }

private:
    core::Delay<core::ms> uptime_{0};
};

/// Reset history that gives the reset kind the test sets, and no counter.
// uses-cert: stamp GOLD E621-1E8F-9127-EA6C
class FakeResets final : public boot::IResetHistory {
public:
    /// Sets the kind of the reset that started this boot.
    // uses-cert: stamp GOLD 50F4-34FF-F5A0-AFBE
    void setKind(boot::ResetKind kind) noexcept { kind_ = kind; }

    /// The kind set last, a power-on at the start.
    // uses-cert: stamp GOLD 141E-D383-4BFF-3A0E
    boot::ResetKind lastReset() const noexcept override { return kind_; }

    /// The fake keeps no counter.
    // uses-cert: stamp GOLD B4DD-2107-3E6D-D522
    std::expected<std::uint8_t, boot::HistoryError> abnormalCount()
        const noexcept override
    {
        return std::unexpected(boot::HistoryError::ReadFailed);
    }

    /// The fake keeps no counter.
    // uses-cert: stamp GOLD C5A4-A166-30E3-3787
    std::expected<void, boot::HistoryError> storeAbnormalCount(
        std::uint8_t count) noexcept override
    {
        static_cast<void>(count);
        return std::unexpected(boot::HistoryError::WriteFailed);
    }

private:
    boot::ResetKind kind_ = boot::ResetKind::PowerOn;
};

}  // namespace ble_maint_test
