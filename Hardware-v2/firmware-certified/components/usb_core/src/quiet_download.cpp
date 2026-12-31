// uses-cert: stamp-file GOLD 25D2-482E-DE97-7120
/// @file
/// Quiet, link away, ROM download.
#include "usb/quiet_download.hpp"

namespace usb {

// uses-cert: stamp GOLD 25C7-4719-E08B-E780
QuietDownload::QuietDownload(const QuietDownloadParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD B134-EC90-40F9-2A9C
void QuietDownload::enter()
{
    parts_.quiet.mute();
    parts_.quiet.analogOff();
    parts_.link.leave();
    parts_.rom.enter();
}

}  // namespace usb
