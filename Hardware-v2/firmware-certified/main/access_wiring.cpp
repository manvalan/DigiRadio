// uses-cert: stamp-file GOLD C020-8F77-8DA7-8324
/// @file
/// Construction of the maintenance access: the BLE and the USB.
#include "wiring.hpp"

namespace firmware {

namespace {

/// What the USB side reads of the groups built before it: the cable comes
/// from the power cell of the health card, the quiet is the one of the
/// restarts.
// uses-cert: stamp GOLD 9991-FBCB-AD14-6492
UsbSideParts usbPartsOf(Foundations& base, Web& web)
{
    return UsbSideParts{base.roaming.guard.busy, base.link.clock,
                        base.link.delay,
                        base.confirmation.gate.fallback.quiet,
                        web.power.cell(), web.members.bound.usb};
}

}  // namespace

/// BLE first, as before the USB existed; the USB task uses the task seam
/// of the link.
// uses-cert: stamp GOLD 3ED0-0C72-2F61-BB44
MaintenanceAccess::MaintenanceAccess(const BleSideParts& ble,
                                     Foundations& base, Web& web,
                                     const boot::IRunCondition& run)
    : ble(ble), usb(usbPartsOf(base, web), base.link.tasks, run)
{
}

}  // namespace firmware
