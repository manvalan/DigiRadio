// uses-cert: stamp-file GOLD 27D2-944E-F72E-355E
/// @file
/// The tuners and the band.

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD 36DC-238B-5D82-800C
RadioHardware::RadioHardware(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners(TunerPorts{parts.transport, parts.loader, parts.stc,
                        parts.stc.clock()}),
      band(parts.loader, tuners, box, parts.images),
      fmLink(parts.transport, parts.loader, parts.stc, Band::Fm),
      dabLink(parts.transport, parts.loader, parts.stc, Band::Dab)
{
}

}  // namespace radio
