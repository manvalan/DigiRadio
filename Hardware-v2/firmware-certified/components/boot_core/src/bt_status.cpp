// uses-cert: stamp-file GOLD BA58-28CA-1D5E-D6A2
/// @file
/// Shared status of the Bluetooth module.

#include "boot/bt_status.hpp"

#include <array>
#include <utility>

#include "boot/json_constants.hpp"

namespace boot {

namespace {

/// Names of the states of the Bluetooth module, in the order of BtStatus.
constexpr auto kBtNames = std::to_array<std::string_view>({
    kJsonBtNotStarted,
    kJsonBtAnalogOff,
    kJsonBtResetting,
    kJsonBtWaitingModule,
    kJsonBtConfiguring,
    kJsonBtReady,
    kJsonBtNoAnswer,
    kJsonBtSettingsNotPersisted,
    kJsonBtSettingsRefused,
    kJsonBtRoleUnsupported,
    kJsonBtStopped,
});
static_assert(kBtNames.size() == std::to_underlying(BtStatus::Stopped) + 1U);

}  // namespace

// uses-cert: stamp GOLD B214-EC20-515E-E329
std::string_view btStatusName(BtStatus status) noexcept
{
    return kBtNames[std::to_underlying(status)];
}

// uses-cert: stamp GOLD 7824-9691-D6A9-5803
void BtStatusCell::set(BtStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 49E1-57D4-0557-9EE9
BtStatus BtStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

}  // namespace boot
