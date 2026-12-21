// uses-cert: stamp-file GOLD 8E42-959E-075B-0797
/// @file
/// Everything the health endpoint reports, gathered as plain values.
#pragma once

#include <cstdint>
#include <optional>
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

/// Facts about the slots that the health card shows: the running slot and
/// whether a safe image is present on the other one.
/// A plain value, grouped so that the report keeps its field count small.
// uses-cert: stamp GOLD DEDF-4C89-6D04-6F3E
struct SlotFacts {
    /// Index of the slot the running firmware was started from.
    std::uint8_t index;
    /// What the running slot holds.
    SlotContent content;
    /// True when a safe image is present on the other slot.
    bool safeAvailable;
};

/// Health of the board together with the boot facts the health card shows.
/// A plain value: rendering it changes nothing.
// uses-cert: stamp GOLD C3A1-4A85-2B73-2816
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
};

}  // namespace boot
