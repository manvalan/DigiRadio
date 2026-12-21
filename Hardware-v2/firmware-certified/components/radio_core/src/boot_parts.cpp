// uses-cert: stamp-file GOLD B272-CDB6-A1AA-0D63
/// @file
/// The application image of a band.

#include "radio/boot_parts.hpp"

namespace radio {

// uses-cert: stamp GOLD E6DF-B179-C78B-69F2
const IImageSource& BootImages::application(Band band) const noexcept
{
    return band == Band::Fm ? fm : dab;
}

}  // namespace radio
