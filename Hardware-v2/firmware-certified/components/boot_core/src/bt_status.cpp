// uses-cert: stamp-file GOLD 5683-35EE-2BE4-3F5F
/// @file
/// Shared status of the Bluetooth module.

#include "boot/bt_status.hpp"

#include <array>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/shown_text.hpp"
#include "boot/shown_text_constants.hpp"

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

// uses-cert: stamp GOLD AE8D-D6B2-5364-1673
void BtStatusCell::set(BtStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
    if (isBtFailure(status)) {
        failure_.store(status, std::memory_order_relaxed);
    } else if (isFresh(status)) {
        failure_.store(BtStatus::NotStarted, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD DB24-8A7D-7C0D-63A1
BtStatus BtStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 1ED5-4356-4A72-4825
void BtStatusCell::reportFirmware(std::string_view version)
{
    std::string shown = shownText(version, kBtShownFirmwareMax);
    const std::scoped_lock guard{lock_};
    firmware_ = std::move(shown);
}

// uses-cert: stamp GOLD D1C2-9C97-B906-3EB1
std::string BtStatusCell::firmware() const
{
    const std::scoped_lock guard{lock_};
    return firmware_;
}

// uses-cert: stamp GOLD A5DA-08A0-68DA-A99A
void BtStatusCell::reportProfileRead(std::string_view value)
{
    const std::scoped_lock guard{lock_};
    profileRead_ = value;
}

// uses-cert: stamp GOLD 16F7-DF42-4E3A-56C9
std::string BtStatusCell::profileRead() const
{
    const std::scoped_lock guard{lock_};
    return profileRead_;
}

// uses-cert: stamp GOLD 7397-2258-0940-8757
void BtStatusCell::reportProfileBefore(std::string_view value)
{
    std::string shown = shownText(value, kBtShownProfileMax);
    const std::scoped_lock guard{lock_};
    profileBefore_ = std::move(shown);
}

// uses-cert: stamp GOLD 58CC-43CB-D9EE-4579
std::string BtStatusCell::profileBefore() const
{
    const std::scoped_lock guard{lock_};
    return profileBefore_;
}

// uses-cert: stamp GOLD 75E4-5C44-0864-6F8E
void BtStatusCell::reportStream(const BtStreamReport& stream)
{
    const std::scoped_lock guard{lock_};
    stream_ = stream;
}

// uses-cert: stamp GOLD 39BD-5264-00AF-E743
BtStreamReport BtStatusCell::stream() const
{
    const std::scoped_lock guard{lock_};
    return stream_;
}

// uses-cert: stamp GOLD 63D1-7F09-41C4-6726
BtStatus BtStatusCell::verdict() const noexcept
{
    const BtStatus failure = failure_.load(std::memory_order_relaxed);
    return failure == BtStatus::NotStarted ? get() : failure;
}

}  // namespace boot
