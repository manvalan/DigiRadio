// uses-cert: stamp-file GOLD 2F7D-1555-7278-97D6
/// @file
/// A BootLoader over the boot fakes.
#pragma once

#include "boot_fakes.hpp"
#include "radio/boot_loader.hpp"

namespace radio_test {

/// Loader with everything it needs.
// uses-cert: stamp GOLD A878-F8A4-1F3D-5684
struct LoaderRig {
    /// Clock, journal and chip.
    Bench bench;
    /// Lines and transport.
    Wires wires{bench};
    /// Synthetic images.
    Images images;
    /// The unit under test.
    radio::BootLoader loader{
        {wires.transport, wires.pin, wires.delay, bench.time},
        {images.patch, images.fm, images.dab},
        {kBootIbias, kBootXtalHz, kBootCtun}};
};

}  // namespace radio_test
