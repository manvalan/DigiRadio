// uses-cert: stamp-file GOLD 07F9-82C2-66E3-813E
/// @file
/// The slot an installation that did not end has touched.
#pragma once

#include "recovery/install_journal.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery/recovery_entry.hpp"

namespace recovery {

/// Judges a touched slot before an installation is refused for good.
// uses-cert: stamp GOLD 3BDE-8346-7550-89D8
class InterruptedSlot {
public:
    /// The refusal that holds. A touched slot that is to be called
    /// installed, or out of tries, is read back first, as a file and as an
    /// image. Right, it is installed; wrong, its first sector is erased
    /// before anything is recorded. While that erase fails the refusal is
    /// Flash, which records no end.
    [[nodiscard]] static InstallRefusal judge(const InstallerPorts& ports,
                                              const RecoveryEntry& entry,
                                              const InstallJournal& journal,
                                              InstallRefusal refusal);

private:
    [[nodiscard]] static bool readsBack(const ISlotFlash& flash,
                                        const RecoveryEntry& entry);
};

}  // namespace recovery
