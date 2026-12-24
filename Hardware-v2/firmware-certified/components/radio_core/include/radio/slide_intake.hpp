// uses-cert: stamp-file GOLD 5B51-F4FA-EEAA-CEC4
/// @file
/// Port of whoever takes the MOT data groups of the service on air.
#pragma once

#include <cstddef>
#include <span>

namespace radio {

/// Takes the data groups of the slideshow as they are read.
// uses-cert: stamp GOLD D5AD-808B-3B5C-510B
class SlideIntake {
public:
    /// Lets the concrete intake release its resources.
    virtual ~SlideIntake() = default;

    /// One data group; its bytes are valid only during the call.
    virtual void accept(std::span<const std::byte> group) = 0;

    /// The service changed or stopped: every picture of it goes.
    virtual void reset() noexcept = 0;
};

}  // namespace radio
