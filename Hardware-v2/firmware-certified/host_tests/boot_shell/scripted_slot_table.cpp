// uses-cert: stamp-file GOLD F2FA-480E-EF56-58F9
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

// uses-cert: stamp GOLD 02AF-029B-DB7C-8756
ScriptedSlotTable::ScriptedSlotTable(std::uint8_t running) noexcept
    : contents_{}, readable_{}, running_(running)
{
    readable_.fill(true);
}

// uses-cert: stamp GOLD 5D97-B196-3752-B6FB
void ScriptedSlotTable::setContent(std::uint8_t index,
                                   boot::SlotContent content) noexcept
{
    contents_[index] = content;
}

// uses-cert: stamp GOLD 0A2F-9533-FA8C-9859
void ScriptedSlotTable::makeUnreadable(std::uint8_t index) noexcept
{
    readable_[index] = false;
}

// uses-cert: stamp GOLD 1CB3-459C-2ABA-B43B
std::expected<boot::SlotInfo, boot::SlotError> ScriptedSlotTable::describe(
    std::uint8_t index)
{
    if (index >= boot::kOtaSlotCount) {
        return std::unexpected(boot::SlotError::IndexOutOfRange);
    }
    if (!readable_[index]) {
        return std::unexpected(boot::SlotError::ReadFailed);
    }
    const boot::RunningState state =
        index == running_ ? boot::RunningState::Running
                          : boot::RunningState::NotRunning;
    return boot::SlotInfo::create(index, contents_[index], state);
}

// uses-cert: stamp GOLD 41E1-7371-0B26-E264
std::uint8_t ScriptedSlotTable::runningIndex() const
{
    return running_;
}

}  // namespace boot_shell_test
