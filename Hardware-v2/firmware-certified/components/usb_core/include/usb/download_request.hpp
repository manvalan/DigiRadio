// uses-cert: stamp-file GOLD A21F-019D-C13C-6950
/// @file
/// The request of the ROM download from the serial port.
#pragma once

#include "core/point.hpp"
#include "usb/i_download_gate.hpp"
#include "usb/i_download_reboot.hpp"
#include "usb/reset_signals.hpp"
#include "usb/usb_types.hpp"

namespace usb {

/// Joins the two ways to ask for the ROM download, the command line
/// "download" and the reset of esptool on DTR and RTS: both ask the gate,
/// then restart. Only the USB cable can ask: no HTTP route, no BLE.
// uses-cert: stamp GOLD 3311-9E30-BBFF-5800
class DownloadRequest {
public:
    /// The gate and the reboot must outlive the request.
    DownloadRequest(const IDownloadGate& gate,
                    IDownloadReboot& reboot) noexcept;

    /// Acts on a command line: only Download asks for the download.
    void onCommand(LineCommand command);

    /// Acts on DTR and RTS set by the host at this instant.
    void onLineState(LineState lines, core::Instant<core::ms> at);

    /// What the last call gave: None when it asked for nothing.
    [[nodiscard]] DownloadOutcome answer() const noexcept;

    /// What the last request gave, for the health card; None before the
    /// first.
    [[nodiscard]] DownloadOutcome last() const noexcept;

private:
    /// Asks the gate and, when it allows, restarts.
    void request();

    const IDownloadGate& gate_;
    IDownloadReboot& reboot_;
    ResetSignals signals_;
    DownloadOutcome answer_ = DownloadOutcome::None;
    DownloadOutcome last_ = DownloadOutcome::None;
};

}  // namespace usb
