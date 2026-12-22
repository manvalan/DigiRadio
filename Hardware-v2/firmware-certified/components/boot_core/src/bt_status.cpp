// uses-cert: stamp-file GOLD 43B5-7A5A-B96A-36A8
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

// uses-cert: stamp GOLD 6D8C-D145-68EA-BAB1
void BtStatusCell::set(BtStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 3054-2FDE-9FB6-4DE3
BtStatus BtStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 7E3E-915E-1C15-4103
void BtStatusCell::reportFirmware(std::string_view version)
{
    const std::scoped_lock guard{lock_};
    firmware_ = version;
}

// uses-cert: stamp GOLD B82F-3902-D07F-12E0
std::string BtStatusCell::firmware() const
{
    const std::scoped_lock guard{lock_};
    return firmware_;
}

}  // namespace boot
