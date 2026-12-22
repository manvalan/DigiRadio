// uses-cert: stamp-file GOLD 4FB1-5F04-D743-358F
/// @file
/// The tuners and the band.

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD 3B9F-58BD-38D1-57B6
RadioHardware::RadioHardware(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners(parts.transport, parts.loader, parts.stc, parts.stc.clock()),
      band(parts.loader, tuners, box),
      fmLink(parts.transport, parts.loader, parts.stc, Band::Fm),
      dabLink(parts.transport, parts.loader, parts.stc, Band::Dab)
{
}

}  // namespace radio
