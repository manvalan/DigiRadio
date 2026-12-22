// uses-cert: stamp-file GOLD 0084-A5B2-B800-A166
/// @file
/// Description of one OTA slot as the boot path sees it.
#pragma once

#include <cstdint>
#include <expected>

#include "core/id_ranges.hpp"

namespace boot {

/// A slot number as received, not yet checked against the slots that exist;
/// core::SlotIndex is the checked one.
using SlotNumber = core::Id<core::SlotTag>;

/// What an OTA slot holds.
enum class SlotContent { Empty, Production, Safe };

/// Whether the firmware running now was started from a slot.
enum class RunningState { Running, NotRunning };

/// Reasons why a slot description cannot be built.
enum class SlotError { IndexOutOfRange, ReadFailed };

/// Immutable description of one OTA slot.
///
/// A description can only be obtained through create(), so every object
/// holds a slot index that exists on the flash.
// uses-cert: stamp GOLD 0957-CF2C-18F2-EEF2
class SlotInfo {
public:
    /// Builds the description, or reports an index that is not an OTA slot.
    [[nodiscard]] static std::expected<SlotInfo, SlotError> create(
        SlotNumber number, SlotContent content, RunningState state) noexcept;

    /// Index of the slot, one that exists on the flash.
    [[nodiscard]] core::SlotIndex index() const noexcept;

    /// What the slot holds.
    [[nodiscard]] SlotContent content() const noexcept;

    /// True when the firmware running now was started from this slot.
    [[nodiscard]] bool isRunning() const noexcept;

private:
    SlotInfo(core::SlotIndex index, SlotContent content,
             RunningState state) noexcept;

    core::SlotIndex index_;
    SlotContent content_;
    RunningState state_;
};

}  // namespace boot
