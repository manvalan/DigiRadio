// uses-cert: stamp-file GOLD EAE5-13E0-3508-2875
/// @file
/// The rule of the board without credentials.

#include "boot/no_credentials_policy.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

namespace {

/// True when the BLE has been checked and offers no way into the board.
// uses-cert: stamp GOLD F196-9514-C493-5C53
bool offersNoWay(BleStatus ble) noexcept
{
    return ble != BleStatus::NotStarted && ble != BleStatus::Running &&
           ble != BleStatus::Locked;
}

}  // namespace

// uses-cert: stamp GOLD 6AA0-42AF-21DB-A340
NoCredentialsPolicy::NoCredentialsPolicy(std::uint32_t startMs) noexcept
    : startMs_(startMs)
{
}

// uses-cert: stamp GOLD 46B7-FEB5-1BEC-7927
void NoCredentialsPolicy::observe(CredentialPresence presence, BleStatus ble,
                                  std::uint32_t nowMs) noexcept
{
    const bool stranded =
        presence == CredentialPresence::Missing && offersNoWay(ble);
    if (stranded && nowMs - startMs_ >= kNoCredentialsSafeDelayMs) {
        verdict_ = NoCredentialsVerdict::GoToSafe;
    }
}

// uses-cert: stamp GOLD 6E92-2C66-B712-D706
NoCredentialsVerdict NoCredentialsPolicy::verdict() const noexcept
{
    return verdict_;
}

}  // namespace boot
