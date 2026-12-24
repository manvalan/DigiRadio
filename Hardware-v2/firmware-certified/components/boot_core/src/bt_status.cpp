// uses-cert: stamp-file GOLD 5FE6-F21B-58D7-8738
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

// uses-cert: stamp GOLD 72E4-01CC-D5BD-002D
void BtStatusCell::set(BtStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
    if (isBtFailure(status)) {
        failure_.store(status, std::memory_order_relaxed);
    } else if (isFresh(status)) {
        failure_.store(BtStatus::NotStarted, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD A385-F3AF-85BC-9280
BtStatus BtStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 26CA-75D4-F088-4AB9
void BtStatusCell::reportFirmware(std::string_view version)
{
    const std::scoped_lock guard{lock_};
    firmware_ = version;
}

// uses-cert: stamp GOLD FF0F-5B68-7D08-2A6D
std::string BtStatusCell::firmware() const
{
    const std::scoped_lock guard{lock_};
    return firmware_;
}

// uses-cert: stamp GOLD 1BB2-48E3-5628-D1C8
void BtStatusCell::reportProfileRead(std::string_view value)
{
    const std::scoped_lock guard{lock_};
    profileRead_ = value;
}

// uses-cert: stamp GOLD E80F-EE4A-13B5-D0F4
std::string BtStatusCell::profileRead() const
{
    const std::scoped_lock guard{lock_};
    return profileRead_;
}

// uses-cert: stamp GOLD A526-387D-4795-2DA3
void BtStatusCell::reportProfileBefore(std::string_view value)
{
    const std::scoped_lock guard{lock_};
    profileBefore_ = value;
}

// uses-cert: stamp GOLD 9C51-58B5-3DBC-E607
std::string BtStatusCell::profileBefore() const
{
    const std::scoped_lock guard{lock_};
    return profileBefore_;
}

// uses-cert: stamp GOLD 3CB0-7237-48EE-ED02
void BtStatusCell::reportStream(const BtStreamReport& stream)
{
    const std::scoped_lock guard{lock_};
    stream_ = stream;
}

// uses-cert: stamp GOLD 48F1-3741-D393-BCF0
BtStreamReport BtStatusCell::stream() const
{
    const std::scoped_lock guard{lock_};
    return stream_;
}

// uses-cert: stamp GOLD 6CE9-C5E0-DCEA-EDC1
BtStatus BtStatusCell::verdict() const noexcept
{
    const BtStatus failure = failure_.load(std::memory_order_relaxed);
    return failure == BtStatus::NotStarted ? get() : failure;
}

}  // namespace boot
