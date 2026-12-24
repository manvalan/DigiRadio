// uses-cert: stamp-file GOLD 5D6A-E8A1-DD52-7FB6
/// @file
/// The slot an installation that did not end has touched.
#pragma once

#include "recovery/install_journal.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery/recovery_entry.hpp"

namespace recovery {

/// Judges a touched slot before it is called installed.
// uses-cert: stamp GOLD 9D70-AD52-C2D0-3A2A
class InterruptedSlot {
public:
    /// The refusal that holds. A touched slot that is to be called
    /// installed is read back first, as a file and as an image; wrong, its
    /// first sector is erased and the refusal is Flash, which records no end.
    [[nodiscard]] static InstallRefusal judge(const InstallerPorts& ports,
                                              const RecoveryEntry& entry,
                                              const InstallJournal& journal,
                                              InstallRefusal refusal);

private:
    [[nodiscard]] static bool readsBack(const ISlotFlash& flash,
                                        const RecoveryEntry& entry);
};

}  // namespace recovery
