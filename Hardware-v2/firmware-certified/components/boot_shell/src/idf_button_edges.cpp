// uses-cert: stamp-file GOLD 2AAB-42BD-AB22-B66C
/// @file
/// The edges of the BOOT button over the interrupt seam.
#include "boot_shell/idf_button_edges.hpp"

#include "boot/boot_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD EEE1-CA96-FC49-E57F
IdfButtonEdges::IdfButtonEdges(IEspGpioIsrApi& isr) noexcept : isr_{isr}
{
}

// uses-cert: stamp GOLD 695C-C2A1-FDFE-4BFC
platform::PlatformStatus IdfButtonEdges::arm()
{
    const auto watched =
        isr_.watchBothEdges(boot::kBootButtonGpio.value());
    if (!watched) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    ring_ = *watched;
    return {};
}

// uses-cert: stamp GOLD D34A-3CA0-4CEF-6C96
button::EdgeBatch IdfButtonEdges::drain(
    std::span<button::Edge, button::kEdgeSlots> out) noexcept
{
    return ring_ == nullptr ? button::EdgeBatch{} : ring_->drain(out);
}

}  // namespace boot_shell
