// uses-cert: stamp-file GOLD FBEF-06D1-463A-034D
/// @file
/// Port of whoever takes the MOT data groups of the service on air.
#pragma once

#include <cstddef>
#include <span>

namespace radio {

/// Takes the data groups of the slideshow as they are read.
// uses-cert: stamp GOLD 318A-8917-68BB-8E77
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
