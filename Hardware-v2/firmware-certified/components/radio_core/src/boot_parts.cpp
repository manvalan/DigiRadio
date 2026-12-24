// uses-cert: stamp-file GOLD 0FF8-0521-4374-775E
/// @file
/// The application image of a band.

#include "radio/boot_parts.hpp"

namespace radio {

// uses-cert: stamp GOLD 1F33-1BC7-2F29-5826
const IImageSource& BootImages::application(Band band) const noexcept
{
    return band == Band::Fm ? fm : dab;
}

}  // namespace radio
