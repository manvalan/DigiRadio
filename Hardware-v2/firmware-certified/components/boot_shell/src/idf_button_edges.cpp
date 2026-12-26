// uses-cert: stamp-file GOLD 9B30-1B38-4A0A-6F84
/// @file
/// The edges of the BOOT button over the interrupt seam.
#include "boot_shell/idf_button_edges.hpp"

#include "boot/boot_constants.hpp"
#include "platform/board_constants.hpp"

// One BOOT pin: boot_core may not see the board, so the two names of GPIO61
// are tied here, where both are seen.
static_assert(boot::kBootButtonGpio == platform::kPinBootButton,
              "the boot key and the board pin are the same GPIO");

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
