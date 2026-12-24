// uses-cert: stamp-file GOLD 8BAF-863F-EB11-08CF
/// @file
/// Reading back, or emptying, a slot left by a try that did not end.

#include "recovery/interrupted_slot.hpp"

#include "recovery/slot_image_writer.hpp"

namespace recovery {

// uses-cert: stamp GOLD 482F-AE4C-B512-2D26
InstallRefusal InterruptedSlot::judge(const InstallerPorts& ports,
                                      const RecoveryEntry& entry,
                                      const InstallJournal& journal,
                                      InstallRefusal refusal)
{
    const bool ending = refusal == InstallRefusal::AlreadyInstalled ||
                        refusal == InstallRefusal::AttemptsExhausted;
    if (!ending || !journal.touched()) {
        return refusal;
    }
    if (readsBack(ports.flash, entry)) {
        return InstallRefusal::AlreadyInstalled;
    }
    if (!eraseFirstSector(ports.flash) || !journal.exhausted()) {
        return InstallRefusal::Flash;
    }
    return InstallRefusal::AttemptsExhausted;
}

// uses-cert: stamp GOLD 0B75-07A2-B030-8A42
bool InterruptedSlot::readsBack(const ISlotFlash& flash,
                                const RecoveryEntry& entry)
{
    const auto file = flash.fileDigest(entry.size());
    const auto image = flash.imageDigest();
    return file && *file == entry.fileDigest() && image &&
           entry.approves(*image);
}

}  // namespace recovery
