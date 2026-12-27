// uses-cert: stamp-file GOLD 7FEB-7E7A-61BB-1C65
/// @file
/// Where the maintenance BLE is, shared between the BLE service that sets it
/// and the health card that shows it.
#pragma once

#include <atomic>
#include <cstdint>

namespace boot {

/// Where the maintenance BLE is. Everything but Running means it is closed.
enum class BleStatus : std::uint8_t {
    /// The first check of the password record has not happened yet.
    NotStarted,
    /// No password was ever set.
    NoPassword,
    /// The stored record is corrupt.
    RecordCorrupt,
    /// The record could not be read, or a newer firmware wrote it: health then
    /// says so in the member of the record.
    StoreUnreadable,
    /// The BLE stack could not start.
    TransportFailed,
    /// The link is up.
    Running,
    /// The link is up but closed to new sessions while a wait after wrong
    /// passwords runs.
    Locked,
    /// The service was shut down.
    Stopped,
    /// The BLE stack needs the default event loop, which does not exist.
    NoEventLoop,
};

/// How many attempts in a row to bring up the BLE stack have failed.
using BleFailureCount = std::uint32_t;

/// The status of the BLE, written by its task and read by other tasks: a
/// status and a count of failures, both atomic, so that neither side waits for
/// the other. A reader that takes the status first sees a count at least as
/// recent as that status.
// uses-cert: stamp GOLD F016-3DFB-94A3-8241
class BleStatusCell {
public:
    /// Starts at NotStarted.
    BleStatusCell() noexcept = default;

    /// Publishes the new status.
    void set(BleStatus status) noexcept;

    /// The status last published.
    [[nodiscard]] BleStatus get() const noexcept;

    /// Records one more failed attempt to bring up the stack.
    void countStackFailure() noexcept;

    /// Records that the stack works: no failure in a row any more.
    void clearStackFailures() noexcept;

    /// The failed attempts since the stack last worked.
    [[nodiscard]] BleFailureCount stackFailuresInARow() const noexcept;

private:
    std::atomic<BleStatus> status_{BleStatus::NotStarted};
    std::atomic<BleFailureCount> failures_{0};
};

}  // namespace boot
