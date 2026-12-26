// uses-cert: stamp-file GOLD CD46-124E-377E-F8FE
/// @file
/// Reading back, or emptying, a slot left by a try that did not end.

#include "recovery/interrupted_slot.hpp"

#include "recovery/install_gate.hpp"
#include "recovery/slot_image_writer.hpp"

namespace recovery {

// uses-cert: stamp GOLD 6278-D236-BBBC-2460
InstallRefusal InterruptedSlot::judge(const InstallerPorts& ports,
                                      const RecoveryEntry& entry,
                                      const InstallJournal& journal,
                                      InstallRefusal refusal)
{
    if (refusal != InstallRefusal::AlreadyInstalled || !journal.touched()) {
        return refusal;
    }
    if (readsBack(ports.target.flash, entry)) {
        return refusal;
    }
    const auto reserved = InstallGate::reserve(ports);
    if (!reserved) {
        return reserved.error();
    }
    // Whether it works or not, the slot stays touched and nothing is closed.
    static_cast<void>(eraseFirstSector(ports.target.flash));
    return InstallRefusal::Flash;
}

// uses-cert: stamp GOLD 3B71-FAA2-9428-E635
bool InterruptedSlot::readsBack(const ISlotFlash& flash,
                                const RecoveryEntry& entry)
{
    const auto file = flash.fileDigest(entry.size());
    const auto image = flash.imageDigest();
    return file && *file == entry.fileDigest() && image &&
           entry.approves(*image);
}

}  // namespace recovery
