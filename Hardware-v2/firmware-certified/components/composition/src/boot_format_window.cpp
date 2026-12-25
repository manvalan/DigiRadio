// uses-cert: stamp-file GOLD 26CF-63B0-46A2-6486
/// @file
/// The window of the format of a blank U3.

#include "composition/boot_format_window.hpp"

namespace composition {

// uses-cert: stamp GOLD 10AF-707F-365C-76F0
storage::FormatHold BootFormatWindow::now() const noexcept
{
    if (sources_.power.now() == boot::UpdatePower::TooLow) {
        return storage::FormatHold::LowPower;
    }
    if (sources_.image.runningState() != boot::BootImageState::Valid) {
        return storage::FormatHold::ImageOnTrial;
    }
    return storage::FormatHold::None;
}

}  // namespace composition
