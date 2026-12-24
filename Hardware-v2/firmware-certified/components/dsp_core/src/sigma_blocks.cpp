// uses-cert: stamp-file GOLD EE83-BEEE-8F7B-86B6
/// @file
/// Splits one SigmaStudio+ transfer into the transfers the chip takes.

#include "dsp/sigma_blocks.hpp"

#include <algorithm>

#include "dsp/dsp_constants.hpp"

namespace dsp {

namespace {

/// The transfer cut into pieces of at most `most` bytes.
// uses-cert: stamp GOLD 8533-63B2-91AA-17D7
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

// uses-cert: stamp GOLD B52A-BA12-6B49-4248
std::vector<BusBlock> blocksOf(AdauAddress first, ByteCount size)
{
    return cut(first, size, ByteCount{kBlockMaxBytes});
}

// uses-cert: stamp GOLD 320A-D912-7175-F8B2
std::vector<BusBlock> safeloadGroupsOf(AdauAddress first, ByteCount size)
{
    return cut(first, size, ByteCount{kSafeloadMaxWords * kCellBytes});
}

}  // namespace dsp
