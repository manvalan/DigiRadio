// uses-cert: stamp-file GOLD 8F6F-FB78-ACA0-2284
/// @file
/// Whether a transfer stays inside the memory and register zones.

#include "dsp/zone_fit.hpp"

#include <algorithm>

#include "dsp/dsp_image_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 677E-52B3-464B-3479
bool insideImageZone(std::uint16_t address, std::size_t size)
{
    return std::ranges::any_of(kImageZones, [=](const ImageZone& zone) {
        return size % zone.wordBytes == 0 && address >= zone.first
            && address + size / zone.wordBytes <= zone.end;
    });
}

}  // namespace dsp
