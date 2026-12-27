// uses-cert: stamp-file GOLD 1262-F982-303B-69F2
/// @file
/// The tuners and the band.

#include "radio/radio_hardware.hpp"

namespace radio {

// uses-cert: stamp GOLD B4E9-EB46-DA30-C9D5
RadioHardware::RadioHardware(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners(TunerPorts{parts.chip.transport, parts.chip.loader,
                        parts.chip.stc, parts.chip.stc.clock(),
                        parts.injection}),
      band(parts.chip.loader, tuners, box, parts.images),
      fmLink(parts.chip.transport, parts.chip.loader, parts.chip.stc,
             Band::Fm),
      dabLink(parts.chip.transport, parts.chip.loader, parts.chip.stc,
              Band::Dab)
{
}

}  // namespace radio
