// uses-cert: stamp-file GOLD 1B04-1678-9C59-7AD6
/// @file
/// The switch to the safe image and the names of its reasons.

#include "boot/safe_switch.hpp"

#include <array>
#include <utility>

namespace boot {

namespace {

/// Names of the reasons, in the order of SafeSwitchReason.
constexpr auto kReasonNames = std::to_array<std::string_view>({
    "no_access_path",
    "boot_button",
    "abnormal_resets",
    "requested",
    "network_stack",
    "guard_unreadable",
    "rejected",
    "rollback",
});
static_assert(kReasonNames.size() ==
              std::to_underlying(SafeSwitchReason::Rollback) + 1U);

}  // namespace

/// The note is written once the slot is selected, so that no switch that did
/// not happen is noted, and before the restart.
// uses-cert: stamp GOLD E69D-ADE7-5FB0-7B8A
std::expected<void, BootError> bootIntoSafeSlot(IBootControl& control,
                                                ISafeSwitchNote& note,
                                                SafeSwitch to)
{
    const auto selected = control.selectSlot(to.slot.value());
    if (!selected) {
        return std::unexpected(selected.error());
    }
    static_cast<void>(note.record(to.reason));
    control.restart();
    return {};
}

// uses-cert: stamp GOLD A1DC-104A-B118-0158
std::string_view safeSwitchReasonName(SafeSwitchReason reason) noexcept
{
    return kReasonNames[std::to_underlying(reason)];
}

}  // namespace boot
