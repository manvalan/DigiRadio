// uses-cert: stamp-file GOLD E4D8-73C2-3185-193D
/// @file
/// A BootLoader over the boot fakes.
#pragma once

#include "boot_fakes.hpp"
#include "crystal_values.hpp"
#include "radio/boot_loader.hpp"
#include "radio/post_boot_configurator.hpp"

namespace radio_test {

/// Loader with everything it needs.
// uses-cert: stamp GOLD ED46-1326-434F-87E5
struct LoaderRig {
    /// Clock, journal and chip.
    Bench bench;
    /// Lines and transport.
    Wires wires{bench};
    /// Synthetic images.
    Images images;
    /// Configuration after BOOT.
    radio::PostBootConfigurator setup{wires.transport};
    /// Crystal values of the boot.
    FixedPowerUp source;
    /// The unit under test.
    radio::BootLoader loader{
        {wires.transport, wires.pin, wires.delay, bench.time, setup},
        {images.patch, images.fm, images.dab},
        source};
};

}  // namespace radio_test
