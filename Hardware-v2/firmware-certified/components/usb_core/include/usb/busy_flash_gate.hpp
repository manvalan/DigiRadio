// uses-cert: stamp-file GOLD 60E8-0E5A-C067-D272
/// @file
/// The gate of the ROM download over the state of the flash.
#pragma once

#include "boot/wifi_roaming.hpp"
#include "usb/i_download_gate.hpp"

namespace usb {

/// Lets the download start only while no update is received and the
/// installer of the recovery image is not at work (condition 3 of the
/// Architetto). An image on trial may: a normal restart after the
/// download rolls it back as before.
// uses-cert: stamp GOLD 2A75-F149-3D54-EA90
class BusyFlashGate final : public IDownloadGate {
public:
    /// The state must outlive the gate.
    explicit BusyFlashGate(const boot::IOtaState& busy) noexcept;

    /// False while the flash is being written.
    [[nodiscard]] bool mayEnter() const override;

private:
    const boot::IOtaState& busy_;
};

}  // namespace usb
