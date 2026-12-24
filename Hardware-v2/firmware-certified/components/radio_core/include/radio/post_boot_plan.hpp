// uses-cert: stamp-file GOLD 6068-B570-AAE1-1E50
/// @file
/// Properties the running application of each band is given.
#pragma once

#include <span>

#include "radio/band.hpp"
#include "radio/property.hpp"

namespace radio {

/// Ordered list of the properties of a band, as the legacy driver sends
/// them. The FM seek limits and spacing differ: they are the certified
/// band and its 50 kHz grid.
// uses-cert: stamp GOLD D4E8-4E19-9ABE-FDFA
class PostBootPlan {
public:
    /// Properties of the band, in the order they are sent.
    [[nodiscard]] static std::span<const Property> forBand(
        Band band) noexcept;
};

}  // namespace radio
