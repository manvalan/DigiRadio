// uses-cert: stamp-file GOLD 26B4-D61E-1E49-BE8E
/// @file
/// The status, copied whole under one lock.

#include "boot/install_status.hpp"

#include <utility>

#include "boot/recovery_section_constants.hpp"

namespace boot {

static_assert(kRecoveryStageNames.size() ==
              std::to_underlying(InstallStage::Retrying) + 1);
static_assert(kRecoverySlotNames.size() ==
              std::to_underlying(CardSlot::Safe) + 1);

// uses-cert: stamp GOLD 1FC3-D38B-33CE-D98C
std::string_view nameOf(InstallStage stage) noexcept
{
    return kRecoveryStageNames[std::to_underlying(stage)];
}

// uses-cert: stamp GOLD 6786-BAB6-4338-6551
std::string_view nameOf(CardSlot slot) noexcept
{
    return kRecoverySlotNames[std::to_underlying(slot)];
}

// uses-cert: stamp GOLD 3AEA-93DA-F4A1-2FDA
void InstallStatusCell::set(const InstallStatus& status)
{
    const std::lock_guard held{mutex_};
    status_ = status;
}

// uses-cert: stamp GOLD 341D-007C-8B9B-91EC
InstallStatus InstallStatusCell::get() const
{
    const std::lock_guard held{mutex_};
    return status_;
}

}  // namespace boot
