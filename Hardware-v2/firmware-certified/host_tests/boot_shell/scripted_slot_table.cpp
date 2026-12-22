// uses-cert: stamp-file GOLD 18C0-07A4-527A-3AFF
/// @file
/// Implementation of the scripted slot table of the sink tests.
#include "scripted_slot_table.hpp"

#include <array>
#include <cstdint>
#include <expected>

#include "boot/boot_constants.hpp"
#include "boot/partition_constants.hpp"
#include "boot/slot_info.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD 7F2A-8A91-9370-0552
ScriptedSlotTable::ScriptedSlotTable(std::uint8_t running) noexcept
    : contents_{}, readable_{}, running_(running)
{
    readable_.fill(true);
}

// uses-cert: stamp GOLD 5536-18B4-77D9-D526
void ScriptedSlotTable::setContent(std::uint8_t index,
                                   boot::SlotContent content) noexcept
{
    contents_[index] = content;
}

// uses-cert: stamp GOLD B6E9-9BAD-6102-E460
void ScriptedSlotTable::makeUnreadable(std::uint8_t index) noexcept
{
    readable_[index] = false;
}

// uses-cert: stamp GOLD 3443-24D8-1910-7165
std::expected<boot::SlotInfo, boot::SlotError> ScriptedSlotTable::describe(
    boot::SlotNumber number)
{
    const std::uint8_t index = number.value();
    if (index >= boot::kOtaSlotCount) {
        return std::unexpected(boot::SlotError::IndexOutOfRange);
    }
    if (!readable_[index]) {
        return std::unexpected(boot::SlotError::ReadFailed);
    }
    const boot::RunningState state =
        index == running_ ? boot::RunningState::Running
                          : boot::RunningState::NotRunning;
    return boot::SlotInfo::create(number, contents_[index], state);
}

// uses-cert: stamp GOLD A6E1-71BE-B27C-C910
boot::SlotNumber ScriptedSlotTable::runningIndex() const
{
    return boot::SlotNumber{running_};
}

}  // namespace boot_shell_test
