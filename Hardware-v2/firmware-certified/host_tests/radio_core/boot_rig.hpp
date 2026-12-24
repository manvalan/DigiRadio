// uses-cert: stamp-file GOLD 5BB7-A666-E023-1E4B
/// @file
/// A BootLoader over the boot fakes.
#pragma once

#include "boot_fakes.hpp"
#include "crystal_values.hpp"
#include "radio/boot_loader.hpp"
#include "radio/post_boot_configurator.hpp"

namespace radio_test {

/// Loader with everything it needs.
// uses-cert: stamp GOLD 3EAD-74E7-F79A-CD6F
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
