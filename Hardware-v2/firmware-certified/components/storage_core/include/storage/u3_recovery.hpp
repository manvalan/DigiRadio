// uses-cert: stamp-file GOLD EFAC-0422-2ECC-9B08
/// @file
/// Brings U3 back to plain SPI whatever state an earlier run left it in,
/// with the sequence of the safe firmware. It writes nothing.
#pragma once

#include "platform/platform_error.hpp"
#include "storage/u3_bit_bang.hpp"

namespace storage {

/// Samples DO with CS high, sends FF FF with DO driven high, resets the
/// part (66, 99) and releases it from deep power-down (AB). Returns the
/// sample; fails, with nothing sent, when the pads cannot be taken. Call it
/// before SPI3 opens.
[[nodiscard]] platform::PlatformResult<DoSample> recoverU3(IU3BitBang& pins);

}  // namespace storage
