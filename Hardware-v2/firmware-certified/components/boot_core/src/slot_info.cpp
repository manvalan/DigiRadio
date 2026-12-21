// uses-cert: stamp-file GOLD 2AE4-F8C1-2064-98E8
/// @file
/// Construction and queries of the OTA slot description.

#include "boot/slot_info.hpp"

#include "boot/partition_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD BCF9-48D9-FE5F-CDBF
std::expected<SlotInfo, SlotError> SlotInfo::create(
    std::uint8_t index, SlotContent content, RunningState state) noexcept
{
    if (index >= kOtaSlotCount) {
        return std::unexpected(SlotError::IndexOutOfRange);
    }
    return SlotInfo(index, content, state);
}

// uses-cert: stamp GOLD 30D4-982D-731A-3A0D
SlotInfo::SlotInfo(std::uint8_t index, SlotContent content,
                   RunningState state) noexcept
    : index_(index), content_(content), state_(state)
{
}

// uses-cert: stamp GOLD EFAA-6703-2683-C819
std::uint8_t SlotInfo::index() const noexcept
{
    return index_;
}

// uses-cert: stamp GOLD B4F8-3C61-F98D-A8FE
SlotContent SlotInfo::content() const noexcept
{
    return content_;
}

// uses-cert: stamp GOLD 6BD1-7A5A-DAD4-0FCB
bool SlotInfo::isRunning() const noexcept
{
    return state_ == RunningState::Running;
}

}  // namespace boot
