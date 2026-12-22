// uses-cert: stamp-file GOLD 5672-0E47-9739-B658
/// @file
/// Whether the radio is what the user listens to now.
#pragma once

#include <cstdint>

namespace radio {

/// What the radio is doing for the user.
enum class RadioUse : std::uint8_t { Listening, OtherSource, Scanning };

/// The port following asks before acting. The composition answers it from
/// the source selector and the scans.
// uses-cert: stamp GOLD 360E-ADA9-0923-55FC
class IRadioUse {
public:
    virtual ~IRadioUse() = default;

    /// The use now.
    [[nodiscard]] virtual RadioUse use() const = 0;
};

}  // namespace radio
