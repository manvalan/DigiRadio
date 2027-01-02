// uses-cert: stamp-file GOLD 74A7-CAB0-9CC4-F656
/// @file
/// The restart into the ROM download of the ESP32-S31.
#pragma once

#include "usb/i_download_reboot.hpp"

namespace usb_shell {

/// Sets FORCE_DOWNLOAD_BOOT of LP_SYSTEM and resets the system, so that
/// the ROM starts its download mode instead of the bootloader. NOT PROVED
/// on hardware: whether the ROM honours the bit, and whether the bit
/// clears at the reset, are measured on board 2 first (condition 5).
/// QuietDownload calls it after the quiet and the exit of the link.
// uses-cert: stamp GOLD E6EB-C968-AB9F-4B9B
class RomDownloadReboot final : public usb::IDownloadReboot {
public:
    /// Does not return.
    void enter() override;
};

}  // namespace usb_shell
