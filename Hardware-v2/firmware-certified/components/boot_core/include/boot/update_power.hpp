// uses-cert: stamp-file GOLD 430F-C386-800F-9E26
/// @file
/// Whether the power lets an update start: an update cut short by a flat
/// cell leaves half an image behind (batteria/02-analisi-piano.md, 2.i).
#pragma once

#include <cstdint>

namespace boot {

/// What the power says about an update now.
enum class UpdatePower : std::uint8_t {
    /// An update may start: input present, or the battery is not low.
    Enough,
    /// The board runs on a low or critical battery: no update starts.
    TooLow,
};

/// Tells whether an update may start, read at the moment it is asked.
// uses-cert: stamp GOLD 8DE7-EA95-08E4-247C
class IUpdatePower {
public:
    /// Lets the concrete source release its resources.
    virtual ~IUpdatePower() = default;

    /// The power for an update now.
    [[nodiscard]] virtual UpdatePower now() const noexcept = 0;
};

}  // namespace boot
