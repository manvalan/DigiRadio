// uses-cert: stamp-file GOLD 95D3-E732-09ED-3651
/// @file
/// Depth of the DMA queue of one I2S channel.
#pragma once

#include <cstdint>

#include "aio/pcm_frame.hpp"

namespace aio {

/// How many buffers the driver chains and how long each one is.
// uses-cert: stamp GOLD B435-BBE8-3222-B38D
struct I2sDmaGeometry {
    /// Number of DMA descriptors; a bare count, with no unit.
    std::uint32_t descriptors;
    /// Frames that each descriptor holds.
    FrameCount framesPerDescriptor;
};

}  // namespace aio
