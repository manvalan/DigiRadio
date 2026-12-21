// uses-cert: stamp-file GOLD 86A3-3835-B8C4-4230
/// @file
/// Everything the health endpoint reports, gathered as plain values.
#pragma once

#include <cstdint>
#include <string>

#include "boot/health_snapshot.hpp"
#include "boot/reset_history.hpp"
#include "boot/slot_info.hpp"

namespace boot {

/// Identity of the firmware build that is running.
// uses-cert: stamp GOLD A28B-7F29-4DE5-9511
struct BuildInfo {
    /// Name and version of the firmware, shown as it is.
    std::string firmware;
};

/// Health of the board together with the boot facts the health card shows.
/// A plain value: rendering it changes nothing.
// uses-cert: stamp GOLD 92B3-2803-78B1-844B
struct HealthReport {
    /// Health at this instant, the same snapshot the confirm policy reads.
    HealthSnapshot snapshot;
    /// Cause of the reset that started the running boot.
    ResetKind reset;
    /// Abnormal resets in a row, as stored.
    std::uint8_t abnormalCount;
    /// Index of the slot the running firmware was started from.
    std::uint8_t runningIndex;
    /// What the running slot holds.
    SlotContent runningContent;
    /// True when a safe image is present on the other slot.
    bool safeSlotAvailable;
    /// True when the running image has been confirmed.
    bool confirmed;
};

}  // namespace boot
