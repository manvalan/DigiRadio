// uses-cert: stamp-file GOLD 7FE8-8B7C-C0E4-DBE9
/// @file
/// Slot table of the sink tests: it answers describe() with the content the
/// test scripted, and counts the calls, so a test can see the double check.
#pragma once

#include <array>
#include <cstdint>
#include <expected>

#include "boot/boot_constants.hpp"
#include "boot/partition_constants.hpp"
#include "boot/slot_info.hpp"
#include "boot/slot_table.hpp"

namespace boot_shell_test {

/// Slot table whose contents the test scripts slot by slot.
// uses-cert: stamp GOLD 709A-7B45-1A1A-7DD7
class ScriptedSlotTable final : public boot::ISlotTable {
public:
    /// Every slot starts empty, with the running index given.
    explicit ScriptedSlotTable(std::uint8_t running) noexcept;

    /// Sets what describe() reports for the slot from now on.
    void setContent(std::uint8_t index, boot::SlotContent content) noexcept;

    /// Makes describe() fail for the slot from now on.
    void makeUnreadable(std::uint8_t index) noexcept;

    /// Describes the scripted slot.
    [[nodiscard]] std::expected<boot::SlotInfo, boot::SlotError> describe(
        std::uint8_t index) override;

    /// Index of the slot the running firmware was started from.
    [[nodiscard]] std::uint8_t runningIndex() const override;

private:
    std::array<boot::SlotContent, boot::kOtaSlotCount> contents_;
    std::array<bool, boot::kOtaSlotCount> readable_;
    std::uint8_t running_;
};

}  // namespace boot_shell_test
