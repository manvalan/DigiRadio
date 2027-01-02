// uses-cert: stamp-file GOLD C4F7-0DA7-1949-F7FD
/// @file
/// The states and decisions of the USB on OTG, as the pure logic sees
/// them.
#pragma once

#include <cstdint>
#include <optional>

namespace usb {

/// The cable as the USB sees it: VBUS_GD of the charger, since the
/// ESP32-S31 does not see VBUS by itself.
enum class CableState : std::uint8_t {
    /// The charger was not read, or VBUS_GD could not be.
    Unknown,
    /// No VBUS: no cable.
    Absent,
    /// VBUS: a cable to a computer or a charger.
    Present,
};

/// Speed of the device on the bus, as the host negotiated it. The device
/// asks for High only (kAskedSpeed) and never forces Full.
enum class UsbSpeed : std::uint8_t {
    /// 12 Mbit/s: a host or hub that has no high speed chose it.
    Full,
    /// 480 Mbit/s: the speed the device asks for.
    High,
};

/// The link as the USB side left it.
enum class LinkState : std::uint8_t {
    /// Stack and PHY not installed: no cable seen yet.
    Off,
    /// Stack and PHY installed, D+ pull-up off: invisible to the host.
    Installed,
    /// D+ pull-up on: the host can enumerate the device.
    Connected,
    /// The host configured the device.
    Mounted,
    /// The install failed: not tried again until the next start.
    Failed,
};

/// What the USB side does after a reading of the cable.
enum class AttachAction : std::uint8_t {
    /// Nothing changes.
    Keep,
    /// Install the PHY and the stack, once, at the first cable.
    Install,
    /// Turn the D+ pull-up on.
    Connect,
    /// Turn the D+ pull-up off.
    Disconnect,
};

/// A command line of the serial port.
enum class LineCommand : std::uint8_t {
    /// A line that is no command, or longer than the limit.
    Unknown,
    /// "hello": who the radio is.
    Hello,
    /// "download", or the reset of esptool on DTR and RTS: restart into
    /// the ROM download.
    Download,
};

/// What the last request of the ROM download gave.
enum class DownloadOutcome : std::uint8_t {
    /// None was made since the start.
    None,
    /// The radio was restarting into the ROM download.
    Entered,
    /// Refused: an OTA or a write of the flash was running.
    RefusedBusy,
};

/// DTR and RTS as the host set them (SET_CONTROL_LINE_STATE of CDC ACM).
// uses-cert: stamp GOLD FD26-721F-FD77-7CEA
struct LineState {
    /// Data Terminal Ready; IO0 low on an auto-reset circuit.
    bool dtr;
    /// Request To Send; EN low on an auto-reset circuit.
    bool rts;

    /// The same two lines.
    [[nodiscard]] constexpr bool operator==(
        const LineState&) const noexcept = default;
};

/// Revision of the chip, as the eFuses give it.
// uses-cert: stamp GOLD 0B8A-058F-35EB-1286
struct ChipRevision {
    /// Major revision.
    std::uint8_t major;
    /// Minor revision.
    std::uint8_t minor;
};

/// What the health card says of the USB.
// uses-cert: stamp GOLD 1700-55F0-A1EC-4F10
struct UsbHealthView {
    /// The cable as last read.
    CableState cable;
    /// The link as the USB side left it.
    LinkState link;
    /// Speed the host negotiated; nothing while the device is not mounted.
    std::optional<UsbSpeed> speed;
    /// Revision of the chip.
    ChipRevision chip;
    /// What the last request of the ROM download gave.
    DownloadOutcome lastDownload;
};

}  // namespace usb
