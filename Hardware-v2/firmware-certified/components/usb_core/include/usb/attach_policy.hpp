// uses-cert: stamp-file GOLD 85DF-E887-1C6D-2CE0
/// @file
/// When the USB side installs, connects and disconnects.
#pragma once

#include "usb/usb_types.hpp"

namespace usb {

/// Decides the step of the link for one reading of the cable. The stack
/// is installed once, at the first cable, and then only connected and
/// disconnected (the D+ pull-up), so no task or buffer comes and goes
/// with the cable. A cable that cannot be read changes nothing.
// uses-cert: stamp GOLD E3EC-798E-8E8D-0B15
class AttachPolicy {
public:
    /// The action for the cable read and the link as it is. Pure.
    [[nodiscard]] AttachAction next(CableState cable,
                                    LinkState link) const noexcept;
};

}  // namespace usb
