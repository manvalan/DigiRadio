// uses-cert: stamp-file GOLD 8F5C-3F18-2709-B89A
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

// uses-cert: stamp GOLD F48B-A4B9-A327-C4D5
ScriptedSlotTable::ScriptedSlotTable(std::uint8_t running) noexcept
    : contents_{}, readable_{}, running_(running)
{
    readable_.fill(true);
}

// uses-cert: stamp GOLD A2D9-2430-60ED-408D
void ScriptedSlotTable::setContent(std::uint8_t index,
                                   boot::SlotContent content) noexcept
{
    contents_[index] = content;
}

// uses-cert: stamp GOLD D75F-DFB9-E8B3-A61D
void ScriptedSlotTable::makeUnreadable(std::uint8_t index) noexcept
{
    readable_[index] = false;
}

// uses-cert: stamp GOLD 5FE7-8492-3B54-760F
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

// uses-cert: stamp GOLD B337-89E6-080E-DE41
boot::SlotNumber ScriptedSlotTable::runningIndex() const
{
    return boot::SlotNumber{running_};
}

}  // namespace boot_shell_test
