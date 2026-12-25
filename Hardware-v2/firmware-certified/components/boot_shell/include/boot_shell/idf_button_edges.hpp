// uses-cert: stamp-file GOLD BEB3-8BAF-8B29-5295
/// @file
/// The edges of the BOOT button, collected by an interrupt.
#pragma once

#include "boot_shell/esp_gpio_isr_api.hpp"
#include "button/edge_source.hpp"

namespace boot_shell {

/// Arms the interrupt of the BOOT pin through the seam and reads its ring.
// uses-cert: stamp GOLD AD69-1DE3-6F25-9AA0
class IdfButtonEdges final : public button::IEdgeSource {
public:
    /// The seam must outlive the source. Touches nothing.
    explicit IdfButtonEdges(IEspGpioIsrApi& isr) noexcept;

    /// Watches the BOOT pin; Driver when the interrupt cannot be set.
    [[nodiscard]] platform::PlatformStatus arm() override;

    /// The edges collected; none before arm() succeeded.
    [[nodiscard]] button::EdgeBatch drain(
        std::span<button::Edge, button::kEdgeSlots> out) noexcept override;

private:
    IEspGpioIsrApi& isr_;
    button::EdgeRing* ring_{nullptr};
};

}  // namespace boot_shell
