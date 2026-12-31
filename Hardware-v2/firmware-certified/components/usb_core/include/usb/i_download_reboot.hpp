// uses-cert: stamp-file GOLD A483-438B-1133-1B82
/// @file
/// Port that restarts the radio into the ROM download.
#pragma once

namespace usb {

/// Restarts into the ROM download, so that esptool can write the flash
/// over the same cable. The real one first runs the quiet switch-off of
/// the OTA (analog domain low, condition 1 of the Architetto) and does
/// not return.
// uses-cert: stamp GOLD 3A93-8238-91AF-8B1A
class IDownloadReboot {
public:
    /// Lets the concrete reboot release its resources.
    virtual ~IDownloadReboot() = default;

    /// Switches off quietly and restarts into the ROM download.
    virtual void enter() = 0;
};

}  // namespace usb
