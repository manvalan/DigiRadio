// uses-cert: stamp-file GOLD 800F-3D73-A582-7A80
/// @file
/// Read-only query of the option "ESP32 I2S", for the code that uses it.
#pragma once

namespace dsp {

/// Tells whether the ESP32 I2S link is in use. It cannot change the option.
// uses-cert: stamp GOLD DEB1-F103-C190-8E2B
class IEspI2sOption {
public:
    /// Lets the concrete query release its resources.
    virtual ~IEspI2sOption() = default;

    /// True only when this board has the ESP32 I2S link on.
    [[nodiscard]] virtual bool enabled() const = 0;
};

}  // namespace dsp
