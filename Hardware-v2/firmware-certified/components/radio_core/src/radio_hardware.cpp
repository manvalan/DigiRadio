// uses-cert: stamp-file GOLD 4D43-655B-EBEF-AA67
/// @file
/// The tuners and the band.

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD CD7B-E9DA-D2A0-7949
RadioHardware::RadioHardware(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners(parts.transport, parts.loader, parts.stc),
      band(parts.loader, tuners, box),
      fmLink(parts.transport, parts.loader, parts.stc, Band::Fm),
      dabLink(parts.transport, parts.loader, parts.stc, Band::Dab)
{
}

}  // namespace radio
