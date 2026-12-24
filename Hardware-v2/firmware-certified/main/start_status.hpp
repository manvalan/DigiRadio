// uses-cert: stamp-file GOLD 0D5E-AEB6-4B0D-9991
/// @file
/// Cells the start path and the Wi-Fi task write and the health card reads.
#pragma once

#include "boot/brownout_tally.hpp"
#include "boot/credential_presence.hpp"
#include "boot/install_status.hpp"
#include "boot/mirror_status_cell.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/safe_copy_section.hpp"
#include "boot/safe_return_status.hpp"
#include "setup_ap/ap_state_cell.hpp"

namespace firmware {

/// The state of the copy of the network and its member of the card.
// uses-cert: stamp GOLD BD57-40BC-636A-0935
struct SafeCopyReport {
    /// Written by the Wi-Fi task.
    boot::MirrorStatusCell cell;
    /// Reads the cell.
    boot::SafeCopySection section{cell};
};

/// What the start and the Wi-Fi task publish for the health card.
// uses-cert: stamp GOLD 4945-1C98-10A6-E8B4
struct StartStatus {
    /// Whether the start found Wi-Fi credentials.
    boot::CredentialPresenceCell wifiPresence;
    /// Whether the network stack started.
    boot::NetworkStackStatusCell stackStatus;
    /// Whether a return to the safe image failed.
    boot::SafeReturnStatusCell safeReturn;
    /// Boots that followed a brownout, counted by the start.
    boot::BrownoutTally brownouts;
    /// State of the setup access point, also read by the pages.
    setup_ap::ApStateCell apState;
    /// Whether the safe image holds the network in use.
    SafeCopyReport safeCopy;
    /// Where the installer of the recovery image is.
    boot::InstallStatusCell install;
};

}  // namespace firmware
