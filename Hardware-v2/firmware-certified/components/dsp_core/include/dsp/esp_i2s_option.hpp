// uses-cert: stamp-file GOLD 0305-F0CB-56A3-D4E0
/// @file
/// Read-only query of the option "ESP32 I2S", for the code that uses it.
#pragma once

namespace dsp {

/// Tells whether the ESP32 I2S link is in use. It cannot change the option.
// uses-cert: stamp GOLD FBF0-1B42-F4BE-ADD9
class IEspI2sOption {
public:
    /// Lets the concrete query release its resources.
    virtual ~IEspI2sOption() = default;

    /// True only when this board has the ESP32 I2S link on.
    [[nodiscard]] virtual bool enabled() const = 0;
};

}  // namespace dsp
