// uses-cert: stamp-file GOLD 7400-6B16-0384-FFC6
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
// uses-cert: stamp GOLD B7E5-4CD5-6597-FCFD
class IUpdatePower {
public:
    /// Lets the concrete source release its resources.
    virtual ~IUpdatePower() = default;

    /// The power for an update now.
    [[nodiscard]] virtual UpdatePower now() const noexcept = 0;
};

}  // namespace boot
