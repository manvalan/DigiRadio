// uses-cert: stamp-file GOLD 4C43-98AA-C60B-7CCA
/// @file
/// Construction and queries of the OTA slot description.

#include "boot/slot_info.hpp"


namespace boot {

// uses-cert: stamp GOLD 4E3F-9AA8-3E1E-A018
std::expected<SlotInfo, SlotError> SlotInfo::create(
    SlotNumber number, SlotContent content, RunningState state) noexcept
{
    const auto index = core::SlotIndex::make(number);
    if (!index) {
        return std::unexpected(SlotError::IndexOutOfRange);
    }
    return SlotInfo(*index, content, state);
}

// uses-cert: stamp GOLD 557A-DE89-2413-B096
SlotInfo::SlotInfo(core::SlotIndex index, SlotContent content,
                   RunningState state) noexcept
    : index_(index), content_(content), state_(state)
{
}

// uses-cert: stamp GOLD 2791-E01B-3201-92BE
core::SlotIndex SlotInfo::index() const noexcept
{
    return index_;
}

// uses-cert: stamp GOLD 3B62-546A-6C77-2EE6
SlotContent SlotInfo::content() const noexcept
{
    return content_;
}

// uses-cert: stamp GOLD 67F0-1C25-CC41-B48E
bool SlotInfo::isRunning() const noexcept
{
    return state_ == RunningState::Running;
}

}  // namespace boot
