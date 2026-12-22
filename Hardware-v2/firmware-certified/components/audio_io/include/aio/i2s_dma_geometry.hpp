// uses-cert: stamp-file GOLD 0B89-01AE-359E-4D64
/// @file
/// Depth of the DMA queue of one I2S channel.
#pragma once

#include <cstdint>

#include "aio/pcm_frame.hpp"

namespace aio {

/// How many buffers the driver chains and how long each one is.
// uses-cert: stamp GOLD 6C28-0D65-C81F-CAF7
struct I2sDmaGeometry {
    /// Number of DMA descriptors; a bare count, with no unit.
    std::uint32_t descriptors;
    /// Frames that each descriptor holds.
    FrameCount framesPerDescriptor;
};

}  // namespace aio
