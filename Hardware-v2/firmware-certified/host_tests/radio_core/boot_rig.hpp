// uses-cert: stamp-file GOLD 2A2B-6BFA-5122-3768
/// @file
/// A BootLoader over the boot fakes.
#pragma once

#include "factory_setup.hpp"
#include "boot_fakes.hpp"
#include "crystal_values.hpp"
#include "radio/boot_loader.hpp"
#include "radio/post_boot_configurator.hpp"

namespace radio_test {

/// Loader with everything it needs.
// uses-cert: stamp GOLD 84E3-F13E-BE0D-00F4
struct LoaderRig {
    /// Clock, journal and chip.
    Bench bench;
    /// Lines and transport.
    Wires wires{bench};
    /// Synthetic images.
    Images images;
    /// Configuration after BOOT.
    radio_test::FactorySetup setup{wires.transport};
    /// Crystal values of the boot.
    FixedPowerUp source;
    /// The unit under test.
    radio::BootLoader loader{
        {wires.transport, wires.pin, wires.delay, bench.time, setup},
        {images.patch, images.fm, images.dab},
        source};
};

}  // namespace radio_test
