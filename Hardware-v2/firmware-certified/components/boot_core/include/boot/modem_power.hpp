// uses-cert: stamp-file GOLD 654A-4B24-D2D3-7C4B
/// @file
/// Port to the power saving of the Wi-Fi modem, for a board left on a
/// critical battery after a refused shutdown.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_error.hpp"

namespace boot {

/// How far the Wi-Fi modem sleeps between beacons. Minimum keeps the radio
/// reachable over Wi-Fi and BLE; Maximum may drop it off the network.
enum class ModemSaving : std::uint8_t { None, Minimum, Maximum };

/// The power saving of the Wi-Fi modem. Bluetooth is not touched.
// uses-cert: stamp GOLD CB26-0E03-3E5C-D443
class IModemPower {
public:
    /// Lets the concrete modem release its resources.
    virtual ~IModemPower() = default;

    /// The saving that holds now.
    [[nodiscard]] virtual std::expected<ModemSaving, BootError> saving()
        const = 0;

    /// Sets the saving of the modem.
    [[nodiscard]] virtual std::expected<void, BootError> setSaving(
        ModemSaving saving) = 0;

protected:
    /// Only concrete modems are built; one is not copied.
    IModemPower() = default;
    IModemPower(const IModemPower&) = delete;
    IModemPower& operator=(const IModemPower&) = delete;
};

}  // namespace boot
