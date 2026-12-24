// uses-cert: stamp-file GOLD 5FAE-DC42-E8DA-3D23
/// @file
/// Level of the BOOT button and the interface that reads it.
#pragma once

namespace boot {

/// Level read on the BOOT pin at one sample.
enum class ButtonLevel { Released, Pressed };

/// Reads the BOOT button. A read changes nothing.
// uses-cert: stamp GOLD 82B3-FBFB-CE8F-8465
class IButton {
public:
    /// Lets the concrete button release its resources.
    virtual ~IButton() = default;

    /// Level of the button at the moment of the read.
    [[nodiscard]] virtual ButtonLevel read() const = 0;
};

}  // namespace boot
