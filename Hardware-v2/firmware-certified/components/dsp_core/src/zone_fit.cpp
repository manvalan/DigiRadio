// uses-cert: stamp-file GOLD 76A5-13EE-C561-BAF5
/// @file
/// Whether a transfer stays inside the memory and register zones.

#include "dsp/zone_fit.hpp"

#include <algorithm>

#include "dsp/dsp_image_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 17E5-1002-0AAF-14CE
bool insideImageZone(std::uint16_t address, std::size_t size)
{
    return std::ranges::any_of(kImageZones, [=](const ImageZone& zone) {
        return size % zone.wordBytes == 0 && address >= zone.first
            && address + size / zone.wordBytes <= zone.end;
    });
}

}  // namespace dsp
