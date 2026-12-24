// uses-cert: stamp-file GOLD F3B3-98DE-B65D-C194
/// @file
/// The tuners and the band.

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD 8939-4FEA-4B4C-3CDC
RadioHardware::RadioHardware(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners(parts.transport, parts.loader, parts.stc, parts.stc.clock()),
      band(parts.loader, tuners, box),
      fmLink(parts.transport, parts.loader, parts.stc, Band::Fm),
      dabLink(parts.transport, parts.loader, parts.stc, Band::Dab)
{
}

}  // namespace radio
