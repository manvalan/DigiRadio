// uses-cert: stamp-file GOLD 9DFD-0E93-084A-6109
/// @file
/// Properties the running application of each band is given.
#pragma once

#include <span>

#include "radio/band.hpp"
#include "radio/property.hpp"
#include "radio/varactor_line.hpp"

namespace radio {

/// Ordered list of the properties of a band, as the legacy driver sends
/// them. The FM seek limits and spacing differ: they are the certified
/// band and its 50 kHz grid.
// uses-cert: stamp GOLD CB14-AC8C-A2E4-5620
class PostBootPlan {
public:
    /// Properties of the band, in the order they are sent, with the DAB
    /// front end of AN851.
    [[nodiscard]] static std::span<const Property> forBand(
        Band band) noexcept;

    /// A property of forBand() as it is sent: on DAB the front end (0x1710,
    /// 0x1711) comes from the line, every other property as planned.
    [[nodiscard]] static Property sent(Band band, const Property& planned,
                                       const VaractorLine& dab) noexcept;
};

}  // namespace radio
