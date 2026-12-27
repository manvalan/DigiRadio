// uses-cert: stamp-file GOLD BEBA-9CCD-562E-9860
/// @file
/// Where the Bluetooth module (BT1058) is, shared between the service that
/// drives it and the health card that shows it.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>

#include "boot/bt_stream_format.hpp"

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
    /// The settings wait for the DSP to give the module its audio clock.
    WaitingDsp,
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

/// Whether the module does not answer or does not take its settings.
[[nodiscard]] bool isBtFailure(BtStatus status) noexcept;

/// The name of the state, as the device sends it in JSON.
[[nodiscard]] std::string_view btStatusName(BtStatus status) noexcept;

/// The status of the Bluetooth module, written by its task and read by the
/// HTTP task. The status is a single atomic value, so that neither side waits
/// for the other; the version text is copied under a short lock.
// uses-cert: stamp GOLD CF21-6066-9A8A-C80A
class BtStatusCell {
public:
    /// Starts at NotStarted.
    BtStatusCell() noexcept = default;

    /// Publishes the new status.
    void set(BtStatus status) noexcept;

    /// The status last published.
    [[nodiscard]] BtStatus get() const noexcept;

    /// What a health check judges: the status, or the last failure while the
    /// retries that follow it have not reached Ready or lost the supply.
    [[nodiscard]] BtStatus verdict() const noexcept;

    /// Keeps the text of the version the module told, made fit to be shown:
    /// printable, no quote nor backslash, at most kBtShownFirmwareMax.
    void reportFirmware(std::string_view version);

    /// The version last told; empty before the first.
    [[nodiscard]] std::string firmware() const;

    /// Keeps the value of PROFILE the module last told.
    void reportProfileRead(std::string_view value);

    /// The value last told; empty before the first.
    [[nodiscard]] std::string profileRead() const;

    /// Keeps the value of PROFILE from before it was written, made fit to be
    /// shown, at most kBtShownProfileMax. The PROFILE read is kept as told:
    /// it is the value saved and written back.
    void reportProfileBefore(std::string_view value);

    /// That value; empty when PROFILE was never replaced.
    [[nodiscard]] std::string profileBefore() const;

    /// Keeps what the module told of its audio stream.
    void reportStream(const BtStreamReport& stream);

    /// What was last kept; nothing known before the first.
    [[nodiscard]] BtStreamReport stream() const;

private:
    std::atomic<BtStatus> status_{BtStatus::NotStarted};
    /// The failure not yet overcome; NotStarted when there is none.
    std::atomic<BtStatus> failure_{BtStatus::NotStarted};
    mutable std::mutex lock_;
    std::string firmware_;
    std::string profileRead_;
    std::string profileBefore_;
    BtStreamReport stream_;
};

}  // namespace boot
