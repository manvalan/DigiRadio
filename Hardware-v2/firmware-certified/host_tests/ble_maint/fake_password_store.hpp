// uses-cert: stamp-file GOLD 84A0-0E2F-9C82-E157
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
// uses-cert: stamp GOLD 0685-361C-C09F-D495
struct StoreLog {
    /// Loads asked for so far.
    std::size_t loads = 0;
    /// Saves that succeeded so far.
    std::size_t saves = 0;
};

/// Store that holds one record in memory and fails on demand. A failed save
/// leaves the old record, as the real store does.
// uses-cert: stamp GOLD 437C-7D47-5AC4-B0BA
class FakePasswordStore final : public ble_maint::IPasswordStore {
public:
    /// Writes its counters in the given log, which must outlive the fake.
    // uses-cert: stamp GOLD 9424-EC7E-28D8-053E
    explicit FakePasswordStore(StoreLog& log) : log_(log) {}

    /// Holds the record as if it had been saved before.
    // uses-cert: stamp GOLD 910C-2E14-ABF5-DF0B
    void hold(const ble_maint::PasswordRecord& record)
    {
        record_ = record;
    }

    /// Forgets the held record, as if it had been deleted.
    // uses-cert: stamp GOLD 0578-BA40-238E-DF1B
    void forget() { record_.reset(); }

    /// Makes the later loads work again.
    // uses-cert: stamp GOLD DC99-1B3D-3537-0B2D
    void loadWorks() { loadFailure_.reset(); }

    /// Makes every later load fail with the error.
    // uses-cert: stamp GOLD 0BF7-7EF6-8AD6-8C3E
    void failLoadWith(ble_maint::StoreError error) { loadFailure_ = error; }

    /// Makes every later save fail with the error.
    // uses-cert: stamp GOLD 2CA2-6574-DA4F-95FE
    void failSaveWith(ble_maint::StoreError error) { saveFailure_ = error; }

    /// The record the store holds now.
    // uses-cert: stamp GOLD 40C1-9AF8-C847-A132
    const std::optional<ble_maint::PasswordRecord>& held() const
    {
        return record_;
    }

    /// The held record, or the failure asked for.
    std::expected<std::optional<ble_maint::PasswordRecord>,
                  ble_maint::StoreError>
    // uses-cert: stamp GOLD A38D-A886-D372-F686
    load() const override
    {
        ++log_.loads;
        if (loadFailure_) {
            return std::unexpected(*loadFailure_);
        }
        return record_;
    }

    /// Replaces the held record, or fails and keeps the old one.
    // uses-cert: stamp GOLD E0D3-62F7-1BDD-271A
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
// uses-cert: stamp GOLD 0555-8FC2-CE74-A470
class FakeClock final : public core::IMonotonicClock {
public:
    /// Sets the uptime that the next reads give.
    // uses-cert: stamp GOLD 2006-704F-0588-7650
    void setUptime(core::Delay<core::ms> uptime) { uptime_ = uptime; }

    /// The instant set last, the boot at the start.
    // uses-cert: stamp GOLD 87A8-412C-F61F-6A26
    core::Instant<core::ms> now() const override
    {
        return test_time::at(uptime_);
    }

private:
    core::Delay<core::ms> uptime_{0};
};

/// Reset history that gives the reset kind the test sets, and no counter.
// uses-cert: stamp GOLD D853-E2D3-5419-6836
class FakeResets final : public boot::IResetHistory {
public:
    /// Sets the kind of the reset that started this boot.
    // uses-cert: stamp GOLD 74FF-CA0F-86EE-0D6C
    void setKind(boot::ResetKind kind) noexcept { kind_ = kind; }

    /// The kind set last, a power-on at the start.
    // uses-cert: stamp GOLD 6B74-2BD8-9237-2FAF
    boot::ResetKind lastReset() const noexcept override { return kind_; }

    /// The fake keeps no counter.
    // uses-cert: stamp GOLD BA4F-344F-7E08-DE7D
    std::expected<std::uint8_t, boot::HistoryError> abnormalCount()
        const noexcept override
    {
        return std::unexpected(boot::HistoryError::ReadFailed);
    }

    /// The fake keeps no counter.
    // uses-cert: stamp GOLD 0A14-9921-FEBD-B8ED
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
