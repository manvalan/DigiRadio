// uses-cert: stamp-file GOLD B994-83D6-7525-E889
/// @file
/// The request of the ROM download, noted for the USB task.
#include "usb/deferred_download.hpp"

namespace usb {

// uses-cert: stamp GOLD 6F50-0828-148F-71D2
void DeferredDownload::enter()
{
    asked_.store(true, std::memory_order_release);
}

// uses-cert: stamp GOLD 6AD6-A322-274D-FF54
bool DeferredDownload::due() const noexcept
{
    return asked_.load(std::memory_order_acquire);
}

}  // namespace usb
