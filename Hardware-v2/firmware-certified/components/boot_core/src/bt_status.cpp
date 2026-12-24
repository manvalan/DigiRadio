// uses-cert: stamp-file GOLD E4F6-0077-446B-0FD6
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
// uses-cert: stamp GOLD 9FA3-043C-8378-62DE
bool isFresh(BtStatus status) noexcept
{
    return status == BtStatus::Ready || status == BtStatus::AnalogOff ||
           status == BtStatus::Stopped;
}

}  // namespace

// uses-cert: stamp GOLD BCE0-A779-8B99-7DFE
bool isBtFailure(BtStatus status) noexcept
{
    return status == BtStatus::NoAnswer ||
           status == BtStatus::SettingsNotPersisted ||
           status == BtStatus::SettingsRefused ||
           status == BtStatus::RoleUnsupported;
}

// uses-cert: stamp GOLD CE99-4267-4F60-F06F
std::string_view btStatusName(BtStatus status) noexcept
{
    return kBtNames[std::to_underlying(status)];
}

// uses-cert: stamp GOLD 752A-F3C0-41C8-1B39
void BtStatusCell::set(BtStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
    if (isBtFailure(status)) {
        failure_.store(status, std::memory_order_relaxed);
    } else if (isFresh(status)) {
        failure_.store(BtStatus::NotStarted, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 7E10-F4A0-7D01-0E0F
BtStatus BtStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD C95A-2EFE-6CB9-F7BC
void BtStatusCell::reportFirmware(std::string_view version)
{
    const std::scoped_lock guard{lock_};
    firmware_ = version;
}

// uses-cert: stamp GOLD 8C69-0875-8E5C-526C
std::string BtStatusCell::firmware() const
{
    const std::scoped_lock guard{lock_};
    return firmware_;
}

// uses-cert: stamp GOLD 7B24-5F2A-BA47-D040
void BtStatusCell::reportProfileRead(std::string_view value)
{
    const std::scoped_lock guard{lock_};
    profileRead_ = value;
}

// uses-cert: stamp GOLD 1864-0149-23B0-D365
std::string BtStatusCell::profileRead() const
{
    const std::scoped_lock guard{lock_};
    return profileRead_;
}

// uses-cert: stamp GOLD 602E-3B3B-B241-37CB
void BtStatusCell::reportProfileBefore(std::string_view value)
{
    const std::scoped_lock guard{lock_};
    profileBefore_ = value;
}

// uses-cert: stamp GOLD 739D-878C-C818-174E
std::string BtStatusCell::profileBefore() const
{
    const std::scoped_lock guard{lock_};
    return profileBefore_;
}

// uses-cert: stamp GOLD 8F86-2045-8BBC-86E0
void BtStatusCell::reportStream(const BtStreamReport& stream)
{
    const std::scoped_lock guard{lock_};
    stream_ = stream;
}

// uses-cert: stamp GOLD 9CDF-F550-586A-D88E
BtStreamReport BtStatusCell::stream() const
{
    const std::scoped_lock guard{lock_};
    return stream_;
}

// uses-cert: stamp GOLD A356-0ADB-CC52-F499
BtStatus BtStatusCell::verdict() const noexcept
{
    const BtStatus failure = failure_.load(std::memory_order_relaxed);
    return failure == BtStatus::NotStarted ? get() : failure;
}

}  // namespace boot
