// uses-cert: stamp-file GOLD 64E7-DFE8-9455-4DBE
/// @file
/// The tuners and the band.

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD 3283-5F91-64E5-E8D5
RadioHardware::RadioHardware(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners(parts.transport, parts.loader, parts.stc, parts.stc.clock()),
      band(parts.loader, tuners, box, parts.images),
      fmLink(parts.transport, parts.loader, parts.stc, Band::Fm),
      dabLink(parts.transport, parts.loader, parts.stc, Band::Dab)
{
}

}  // namespace radio
