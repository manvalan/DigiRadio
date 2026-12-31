// uses-cert: stamp-file GOLD BD60-82B4-1221-F273
/// @file
/// When the USB side installs, connects and disconnects.
#pragma once

#include "usb/usb_types.hpp"

namespace usb {

/// Decides the step of the link for one reading of the cable. The stack
/// is installed once, at the first cable, and then only connected and
/// disconnected (the D+ pull-up), so no task or buffer comes and goes
/// with the cable. A cable that cannot be read counts as there: without
/// the charger the cable powers the radio (usb-otg.md, 7.2 point 4).
// uses-cert: stamp GOLD 32C5-114B-08CB-5E48
class AttachPolicy {
public:
    /// The action for the cable read and the link as it is. Pure.
    [[nodiscard]] AttachAction next(CableState cable,
                                    LinkState link) const noexcept;
};

}  // namespace usb
