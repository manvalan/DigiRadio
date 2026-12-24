// uses-cert: stamp-file GOLD 447B-5F9E-3FD0-B4AE
/// @file
/// Port that reads the time since boot.
#pragma once

#include "dsp/boot_instant.hpp"

namespace dsp {

/// Clock of the DSP code.
// uses-cert: stamp GOLD 77C8-0254-7206-4B3C
class IDspClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IDspClock() = default;

    /// The instant now.
    [[nodiscard]] virtual BootInstant now() const = 0;
};

}  // namespace dsp
