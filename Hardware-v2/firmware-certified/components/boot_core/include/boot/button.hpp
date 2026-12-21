// uses-cert: stamp-file GOLD BA1B-6E54-4DFB-00A6
/// @file
/// Level of the BOOT button and the interface that reads it.
#pragma once

namespace boot {

/// Level read on the BOOT pin at one sample.
enum class ButtonLevel { Released, Pressed };

/// Reads the BOOT button. A read changes nothing.
// uses-cert: stamp GOLD F085-56B3-7EEE-86E5
class IButton {
public:
    /// Lets the concrete button release its resources.
    virtual ~IButton() = default;

    /// Level of the button at the moment of the read.
    [[nodiscard]] virtual ButtonLevel read() const = 0;
};

}  // namespace boot
