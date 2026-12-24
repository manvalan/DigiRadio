// uses-cert: stamp-file GOLD 0F4F-D7E9-FC62-5AA6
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

namespace {

/// True where the slot is touched and not yet proven whole again.
// uses-cert: stamp GOLD 52C6-8D4E-09EA-EAB7
bool isSlotInDoubt(InstallStage stage) noexcept
{
    switch (stage) {
    case InstallStage::Idle:
    case InstallStage::Fetching:
    case InstallStage::Verified:
    case InstallStage::Done:
    case InstallStage::Failed:
        return false;
    default:
        return true;
    }
}

}  // namespace

// uses-cert: stamp GOLD E965-8028-6D8F-5A5D
std::optional<bool> InstallStatus::safeImageStands() const noexcept
{
    if (isSlotInDoubt(stage)) {
        return false;
    }
    if (slot == CardSlot::Unknown) {
        return std::nullopt;
    }
    return slot == CardSlot::Safe;
}

// uses-cert: stamp GOLD 3530-9257-05C8-BB0B
bool InstallStatus::isRewritingSlot() const noexcept
{
    return isSlotInDoubt(stage) && stage != InstallStage::Retrying;
}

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

// uses-cert: stamp GOLD 84AA-FC35-D7C8-B69D
void InstallStatusCell::set(const InstallStatus& status)
{
    const std::lock_guard held{mutex_};
    status_ = status;
    touched_ = touched_ || isSlotInDoubt(status.stage);
}

// uses-cert: stamp GOLD 5232-8377-97FC-24FD
InstallStatus InstallStatusCell::get() const
{
    const std::lock_guard held{mutex_};
    return status_;
}

// uses-cert: stamp GOLD F982-D0FB-F3BC-4E63
std::optional<bool> InstallStatusCell::standingSinceTouched() const
{
    const std::lock_guard held{mutex_};
    if (!touched_) {
        return std::nullopt;
    }
    return status_.safeImageStands().value_or(false);
}

}  // namespace boot
