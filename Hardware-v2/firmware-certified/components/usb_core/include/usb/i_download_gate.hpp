// uses-cert: stamp-file GOLD EDAB-BE61-544A-E42B
/// @file
/// Port that says whether the radio may restart into the ROM download.
#pragma once

namespace usb {

/// Tells whether the ROM download may start now: not while an OTA or a
/// write of the flash runs, as for the writes of the API. An image in
/// trial may: after the download a normal restart rolls it back as
/// before (condition 3 of the Architetto).
// uses-cert: stamp GOLD 298B-3182-E43B-EFDB
class IDownloadGate {
public:
    /// Lets the concrete gate release its resources.
    virtual ~IDownloadGate() = default;

    /// True when nothing forbids the download now.
    [[nodiscard]] virtual bool mayEnter() const = 0;
};

}  // namespace usb
