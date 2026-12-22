// uses-cert: stamp-file GOLD 2A81-32BE-3737-9EFA
/// @file
/// The tuners and the band.

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD 4C72-06AC-5952-1940
RadioHardware::RadioHardware(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners(parts.transport, parts.loader, parts.stc),
      band(parts.loader, tuners, box)
{
}

}  // namespace radio
