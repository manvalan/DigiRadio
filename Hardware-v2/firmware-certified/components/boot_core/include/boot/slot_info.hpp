// uses-cert: stamp-file GOLD 1FCF-557C-5C92-19E4
/// @file
/// Description of one OTA slot as the boot path sees it.
#pragma once

#include <cstdint>
#include <expected>

namespace boot {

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
// uses-cert: stamp GOLD 5832-DD14-918C-B131
class SlotInfo {
public:
    /// Builds the description, or reports an index that is not an OTA slot.
    [[nodiscard]] static std::expected<SlotInfo, SlotError> create(
        std::uint8_t index, SlotContent content, RunningState state) noexcept;

    /// Index of the slot, always below kOtaSlotCount.
    [[nodiscard]] std::uint8_t index() const noexcept;

    /// What the slot holds.
    [[nodiscard]] SlotContent content() const noexcept;

    /// True when the firmware running now was started from this slot.
    [[nodiscard]] bool isRunning() const noexcept;

private:
    SlotInfo(std::uint8_t index, SlotContent content,
             RunningState state) noexcept;

    std::uint8_t index_;
    SlotContent content_;
    RunningState state_;
};

}  // namespace boot
