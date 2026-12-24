// uses-cert: stamp-file GOLD FC41-20A1-075E-F11B
/// @file
/// Splits one SigmaStudio+ transfer into the transfers the chip takes. Pure.
#pragma once

#include <vector>

#include "dsp/adau_address.hpp"
#include "dsp/byte_count.hpp"

namespace dsp {

/// One transfer of a larger one.
// uses-cert: stamp GOLD E81B-0E1B-A7AF-8D9C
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
