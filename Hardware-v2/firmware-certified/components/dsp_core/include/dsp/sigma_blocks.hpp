// uses-cert: stamp-file GOLD 2D55-8B82-D255-73C4
/// @file
/// Splits one SigmaStudio+ transfer into the transfers the chip takes. Pure.
#pragma once

#include <vector>

#include "dsp/adau_address.hpp"
#include "dsp/byte_count.hpp"

namespace dsp {

/// One transfer of a larger one.
// uses-cert: stamp GOLD 4901-A8C6-CDD6-45A6
struct BusBlock {
    /// Where it goes on the chip.
    AdauAddress address;
    /// Where its bytes start in the whole transfer.
    ByteCount offset;
    /// How many bytes it has.
    ByteCount size;
};

/// Blocks of at most kBlockMaxBytes, one SPI transfer each. The transfer
/// stays inside one zone and is a whole number of its words.
[[nodiscard]] std::vector<BusBlock> blocksOf(
    AdauAddress first, ByteCount size);

/// Groups of at most kSafeloadMaxWords cells, one safeload each. Each group
/// is atomic on the chip; the whole transfer is not.
[[nodiscard]] std::vector<BusBlock> safeloadGroupsOf(
    AdauAddress first, ByteCount size);

}  // namespace dsp
