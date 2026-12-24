// uses-cert: stamp-file GOLD 9E63-8E67-1870-A4FD
/// @file
/// Construction and queries of the OTA slot description.

#include "boot/slot_info.hpp"


namespace boot {

// uses-cert: stamp GOLD 168A-55BE-E254-1E9A
std::expected<SlotInfo, SlotError> SlotInfo::create(
    SlotNumber number, SlotContent content, RunningState state) noexcept
{
    const auto index = core::SlotIndex::make(number);
    if (!index) {
        return std::unexpected(SlotError::IndexOutOfRange);
    }
    return SlotInfo(*index, content, state);
}

// uses-cert: stamp GOLD 2CC1-6197-AC99-F37E
SlotInfo::SlotInfo(core::SlotIndex index, SlotContent content,
                   RunningState state) noexcept
    : index_(index), content_(content), state_(state)
{
}

// uses-cert: stamp GOLD CAE4-5896-9714-2950
core::SlotIndex SlotInfo::index() const noexcept
{
    return index_;
}

// uses-cert: stamp GOLD D173-F244-9CB0-2D6A
SlotContent SlotInfo::content() const noexcept
{
    return content_;
}

// uses-cert: stamp GOLD A2DE-A05A-ABA7-8022
bool SlotInfo::isRunning() const noexcept
{
    return state_ == RunningState::Running;
}

}  // namespace boot
