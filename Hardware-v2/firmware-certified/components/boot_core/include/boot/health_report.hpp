// uses-cert: stamp-file GOLD 6598-EB48-9D78-1C9B
/// @file
/// Everything the health endpoint reports, gathered as plain values.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "boot/ble_status.hpp"
#include "boot/credential_presence.hpp"
#include "boot/health_snapshot.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/reset_history.hpp"
#include "boot/roam_types.hpp"
#include "boot/saved_network.hpp"
#include "boot/slot_info.hpp"

namespace boot {

/// Identity of the firmware build that is running.
// uses-cert: stamp GOLD A1F5-82E5-5773-333D
struct BuildInfo {
    /// Name and version of the firmware, shown as it is.
    std::string firmware;
};

/// Facts about the slots that the health card shows: the running slot and
/// whether a safe image is present on the other one.
/// A plain value, grouped so that the report keeps its field count small.
// uses-cert: stamp GOLD 7D82-0DF8-99D7-5AD6
struct SlotFacts {
    /// Number of the slot the running firmware was started from, as the
    /// board reports it.
    SlotNumber index{0};
    /// What the running slot holds.
    SlotContent content;
    /// True when a safe image is present on the other slot.
    bool safeAvailable;
};

/// The radio side of the health card: the link, the roaming and the BLE.
// uses-cert: stamp GOLD A2A2-8397-C85F-863F
struct RadioHealth {
    /// The node the station is joined to, empty when not connected.
    std::optional<LinkInfo> link;
    /// What the roaming did so far.
    RoamStats roam;
    /// Where the maintenance BLE is.
    BleStatus ble = BleStatus::NotStarted;
    /// Whether the start found Wi-Fi credentials.
    CredentialPresence credentials = CredentialPresence::Present;
    /// Whether the network stack started.
    NetworkStackStatus stack = NetworkStackStatus::Started;
    /// Failed attempts in a row to bring up the BLE stack.
    BleFailureCount bleFailuresInARow = 0;
    /// Where the joined network is stored; empty without an address.
    std::optional<CredentialOrigin> origin{};
};

/// Health of the board together with the boot facts the health card shows.
/// A plain value: rendering it changes nothing.
// uses-cert: stamp GOLD F254-AB8E-FF87-92DD
struct HealthReport {
    /// Health at this instant, the same snapshot the confirm policy reads.
    HealthSnapshot snapshot;
    /// Cause of the reset that started the running boot.
    ResetKind reset;
    /// Abnormal resets in a row, as stored; empty when the counter could not
    /// be read, so that no made-up count is ever shown.
    std::optional<std::uint8_t> abnormalCount;
    /// Failure of the boot history during this boot, empty when none failed.
    std::optional<HistoryError> historyError;
    /// Slot facts: the running slot and the safe image.
    SlotFacts slot;
    /// True when the running image has been confirmed.
    bool confirmed;
    /// The radio link and the roaming.
    RadioHealth radio{};
};

}  // namespace boot
