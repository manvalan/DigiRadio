// uses-cert: stamp-file GOLD 49CF-40C0-B37E-0054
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
};

/// The status of the BLE, written by its task and read by the HTTP task. A
/// single atomic value, so that neither side waits for the other.
// uses-cert: stamp GOLD 8BBB-8B85-904C-5C1B
class BleStatusCell {
public:
    /// Starts at NotStarted.
    BleStatusCell() noexcept = default;

    /// Publishes the new status.
    void set(BleStatus status) noexcept;

    /// The status last published.
    [[nodiscard]] BleStatus get() const noexcept;

private:
    std::atomic<BleStatus> status_{BleStatus::NotStarted};
};

}  // namespace boot
