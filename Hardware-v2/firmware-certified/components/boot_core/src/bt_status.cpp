// uses-cert: stamp-file GOLD 3CE9-6D82-1947-B92B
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
    kJsonBtWaitingDsp,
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

// uses-cert: stamp GOLD 2A5A-5C7C-B0A6-97C9
void BtStatusCell::set(BtStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
    if (isBtFailure(status)) {
        failure_.store(status, std::memory_order_relaxed);
    } else if (isFresh(status)) {
        failure_.store(BtStatus::NotStarted, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 6523-9E2B-442F-D875
BtStatus BtStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 08AE-C058-1EB6-79AB
void BtStatusCell::reportFirmware(std::string_view version)
{
    const std::scoped_lock guard{lock_};
    firmware_ = version;
}

// uses-cert: stamp GOLD F888-D966-E402-DFB4
std::string BtStatusCell::firmware() const
{
    const std::scoped_lock guard{lock_};
    return firmware_;
}

// uses-cert: stamp GOLD 34F2-D226-2BAB-0CCE
void BtStatusCell::reportProfileRead(std::string_view value)
{
    const std::scoped_lock guard{lock_};
    profileRead_ = value;
}

// uses-cert: stamp GOLD 67AA-8616-03CF-5794
std::string BtStatusCell::profileRead() const
{
    const std::scoped_lock guard{lock_};
    return profileRead_;
}

// uses-cert: stamp GOLD EF54-10F8-49D4-163A
void BtStatusCell::reportProfileBefore(std::string_view value)
{
    const std::scoped_lock guard{lock_};
    profileBefore_ = value;
}

// uses-cert: stamp GOLD F90C-41A0-4D69-34DB
std::string BtStatusCell::profileBefore() const
{
    const std::scoped_lock guard{lock_};
    return profileBefore_;
}

// uses-cert: stamp GOLD 86D6-8AEE-7B5E-3365
BtStatus BtStatusCell::verdict() const noexcept
{
    const BtStatus failure = failure_.load(std::memory_order_relaxed);
    return failure == BtStatus::NotStarted ? get() : failure;
}

}  // namespace boot
