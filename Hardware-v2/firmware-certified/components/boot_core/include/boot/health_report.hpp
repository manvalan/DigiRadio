// uses-cert: stamp-file GOLD C058-2ED6-C85D-29C5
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
#include "boot/safe_return_status.hpp"
#include "boot/slot_info.hpp"

namespace boot {

/// Identity of the firmware build that is running.
// uses-cert: stamp GOLD A28B-7F29-4DE5-9511
struct BuildInfo {
    /// Name and version of the firmware, shown as it is.
    std::string firmware;
};

/// Facts about the slots that the health card shows: the running slot and
/// whether a safe image is present on the other one.
/// A plain value, grouped so that the report keeps its field count small.
// uses-cert: stamp GOLD 55FD-2BE4-9B5B-EC03
struct SlotFacts {
    /// Index of the slot the running firmware was started from.
    std::uint8_t index;
    /// What the running slot holds.
    SlotContent content;
    /// True when a safe image is present on the other slot.
    bool safeAvailable;
    /// Whether a return to the safe image failed in this boot.
    SafeReturnStatus safeReturn = SafeReturnStatus::NotFailed;
};

/// The radio side of the health card: the link, the roaming and the BLE.
// uses-cert: stamp GOLD 9083-EC5D-5758-6BBD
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
};

/// Health of the board together with the boot facts the health card shows.
/// A plain value: rendering it changes nothing.
// uses-cert: stamp GOLD 08C0-2424-5F40-97A2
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
