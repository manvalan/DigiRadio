// uses-cert: stamp-file GOLD 35B8-BDE8-9E4E-E6EB
/// @file
/// The tuners and the band.

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD C957-CB71-8083-4A9A
RadioHardware::RadioHardware(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners(parts.transport, parts.loader, parts.stc, parts.stc.clock()),
      band(parts.loader, tuners, box)
{
}

}  // namespace radio
