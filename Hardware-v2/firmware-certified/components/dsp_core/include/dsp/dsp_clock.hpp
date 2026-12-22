// uses-cert: stamp-file GOLD F030-DC58-AD48-332D
/// @file
/// Port that reads the time since boot.
#pragma once

#include "dsp/boot_instant.hpp"

namespace dsp {

/// Clock of the DSP code.
// uses-cert: stamp GOLD 4150-148A-57ED-5D54
class IDspClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IDspClock() = default;

    /// The instant now.
    [[nodiscard]] virtual BootInstant now() const = 0;
};

}  // namespace dsp
