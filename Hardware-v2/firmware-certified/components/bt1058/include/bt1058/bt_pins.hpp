// uses-cert: stamp-file GOLD 8F53-8E1A-408E-1E6D
/// @file
/// The two control pins of the BT1058 and the seam that drives them.
#pragma once

namespace bt1058 {

/// Control pins of the module.
enum class BtPin {
    /// RESET, active low.
    Reset,
    /// SYS_CTRL, the power on/off pin.
    SysCtrl,
};

/// What the processor does with a pin.
enum class BtPinMode {
    /// Drives the pin low.
    Low,
    /// Drives the pin high.
    High,
    /// Input without pull: the processor neither drives nor feeds the pin.
    Float,
};

/// The processor side of the control pins, one call per change.
// uses-cert: stamp GOLD 6A01-3667-951D-21BB
class IBtPins {
public:
    /// Lets the concrete pins release their resources.
    virtual ~IBtPins() = default;

    /// Puts the pin in the mode.
    virtual void set(BtPin pin, BtPinMode mode) = 0;
};

}  // namespace bt1058
