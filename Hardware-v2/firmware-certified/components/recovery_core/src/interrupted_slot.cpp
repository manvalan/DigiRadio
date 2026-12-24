// uses-cert: stamp-file GOLD 7371-91F6-9A6B-C2DC
/// @file
/// Reading back, or emptying, a slot left by a try that did not end.

#include "recovery/interrupted_slot.hpp"

#include "recovery/slot_image_writer.hpp"

namespace recovery {

// uses-cert: stamp GOLD 6D05-C7C4-6DE6-BF23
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
