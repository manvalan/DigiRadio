// uses-cert: stamp-file GOLD 0602-FCED-E4F7-4A29
/// @file
/// Splits one SigmaStudio+ transfer into the transfers the chip takes.

#include "dsp/sigma_blocks.hpp"

#include <algorithm>

#include "dsp/dsp_constants.hpp"

namespace dsp {

namespace {

/// The transfer cut into pieces of at most `most` bytes.
// uses-cert: stamp GOLD B86A-B42D-006E-E42B
std::vector<BusBlock> cut(AdauAddress first, ByteCount size, ByteCount most)
{
    std::vector<BusBlock> blocks;
    AdauAddress address = first;
    for (std::size_t at = 0; at < size.value(); at += most.value()) {
        const ByteCount taken{std::min(most.value(), size.value() - at)};
        blocks.push_back({address, ByteCount{at}, taken});
        address = address.advancedPast(taken);
    }
    return blocks;
}

}  // namespace

// uses-cert: stamp GOLD 5134-ED1C-7199-4821
std::vector<BusBlock> blocksOf(AdauAddress first, ByteCount size)
{
    return cut(first, size, ByteCount{kBlockMaxBytes});
}

// uses-cert: stamp GOLD 2258-00BE-DF5C-6CFF
std::vector<BusBlock> safeloadGroupsOf(AdauAddress first, ByteCount size)
{
    return cut(first, size, ByteCount{kSafeloadMaxWords * kCellBytes});
}

}  // namespace dsp
