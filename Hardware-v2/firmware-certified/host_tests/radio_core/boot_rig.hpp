// uses-cert: stamp-file GOLD A385-B8D8-36AA-F718
/// @file
/// A BootLoader over the boot fakes.
#pragma once

#include "boot_fakes.hpp"
#include "radio/boot_loader.hpp"
#include "radio/post_boot_configurator.hpp"

namespace radio_test {

/// Loader with everything it needs.
// uses-cert: stamp GOLD EC47-9902-62A2-2E02
struct LoaderRig {
    /// Clock, journal and chip.
    Bench bench;
    /// Lines and transport.
    Wires wires{bench};
    /// Synthetic images.
    Images images;
    /// Configuration after BOOT.
    radio::PostBootConfigurator setup{wires.transport};
    /// The unit under test.
    radio::BootLoader loader{
        {wires.transport, wires.pin, wires.delay, bench.time, setup},
        {images.patch, images.fm, images.dab},
        {kBootIbias, kBootXtalHz, kBootCtun}};
};

}  // namespace radio_test
