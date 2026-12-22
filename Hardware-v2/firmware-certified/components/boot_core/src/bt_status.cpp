// uses-cert: stamp-file GOLD 9BEB-AB91-DA2F-3F4F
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

/// Whether the status ends the story of an earlier failure.
// uses-cert: stamp GOLD 89B4-2376-62FD-0DA9
bool isFresh(BtStatus status) noexcept
{
    return status == BtStatus::Ready || status == BtStatus::AnalogOff ||
           status == BtStatus::Stopped;
}

}  // namespace

// uses-cert: stamp GOLD D274-3FAC-B4AB-E741
bool isBtFailure(BtStatus status) noexcept
{
    return status == BtStatus::NoAnswer ||
           status == BtStatus::SettingsNotPersisted ||
           status == BtStatus::SettingsRefused ||
           status == BtStatus::RoleUnsupported;
}

// uses-cert: stamp GOLD B214-EC20-515E-E329
std::string_view btStatusName(BtStatus status) noexcept
{
    return kBtNames[std::to_underlying(status)];
}

// uses-cert: stamp GOLD 625B-60BF-D9E7-99E0
void BtStatusCell::set(BtStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
    if (isBtFailure(status)) {
        failure_.store(status, std::memory_order_relaxed);
    } else if (isFresh(status)) {
        failure_.store(BtStatus::NotStarted, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 68A5-CEFF-3212-F683
BtStatus BtStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 64DE-2D21-FFEA-B132
void BtStatusCell::reportFirmware(std::string_view version)
{
    const std::scoped_lock guard{lock_};
    firmware_ = version;
}

// uses-cert: stamp GOLD D5FF-1404-2598-A3C3
std::string BtStatusCell::firmware() const
{
    const std::scoped_lock guard{lock_};
    return firmware_;
}

// uses-cert: stamp GOLD AF46-D9A5-79D1-0082
BtStatus BtStatusCell::verdict() const noexcept
{
    const BtStatus failure = failure_.load(std::memory_order_relaxed);
    return failure == BtStatus::NotStarted ? get() : failure;
}

}  // namespace boot
