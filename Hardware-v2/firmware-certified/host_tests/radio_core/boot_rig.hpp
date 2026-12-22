// uses-cert: stamp-file GOLD F5B9-681D-D52C-20A9
/// @file
/// A BootLoader over the boot fakes.
#pragma once

#include "boot_fakes.hpp"
#include "crystal_values.hpp"
#include "radio/boot_loader.hpp"
#include "radio/post_boot_configurator.hpp"

namespace radio_test {

/// Loader with everything it needs.
// uses-cert: stamp GOLD FCBC-C361-CB7C-A7B1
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
        kBootParams};
};

}  // namespace radio_test
