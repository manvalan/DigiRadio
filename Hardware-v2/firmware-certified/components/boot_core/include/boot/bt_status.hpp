// uses-cert: stamp-file GOLD 61AB-E6FC-837D-A832
/// @file
/// Where the Bluetooth module (BT1058) is, shared between the service that
/// drives it and the health card that shows it.
#pragma once

#include <atomic>
#include <cstdint>
#include <string_view>

namespace boot {

/// Where the Bluetooth module is.
enum class BtStatus : std::uint8_t {
    /// The service has not started yet.
    NotStarted,
    /// The analog section is off: the pins of the module are in high
    /// impedance.
    AnalogOff,
    /// RESET and SYS_CTRL are held low.
    Resetting,
    /// Waiting for the banner of the module or for its answer to AT.
    WaitingModule,
    /// The settings of the module are being aligned.
    Configuring,
    /// The module is configured and ready.
    Ready,
    /// No answer within the time; a new attempt follows after the pause.
    NoAnswer,
    /// The settings do not survive the restart of the module.
    SettingsNotPersisted,
    /// The module refused the settings.
    SettingsRefused,
    /// The module refused every command that sets the role "source".
    RoleUnsupported,
    /// The service was shut down.
    Stopped,
};

/// The name of the state, as the device sends it in JSON.
[[nodiscard]] std::string_view btStatusName(BtStatus status) noexcept;

/// The status of the Bluetooth module, written by its task and read by the
/// HTTP task. A single atomic value, so that neither side waits for the other.
// uses-cert: stamp GOLD 5253-093E-E061-5323
class BtStatusCell {
public:
    /// Starts at NotStarted.
    BtStatusCell() noexcept = default;

    /// Publishes the new status.
    void set(BtStatus status) noexcept;

    /// The status last published.
    [[nodiscard]] BtStatus get() const noexcept;

private:
    std::atomic<BtStatus> status_{BtStatus::NotStarted};
};

}  // namespace boot
