// uses-cert: stamp-file GOLD 4F06-B7FE-13C4-ACD6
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

// uses-cert: stamp GOLD DC2E-14C4-A4A1-1F2A
NoCredentialsPolicy::NoCredentialsPolicy(core::Instant<core::ms> start) noexcept
    : start_(start)
{
}

// uses-cert: stamp GOLD 3F05-BA1E-1035-27AF
void NoCredentialsPolicy::observe(CredentialPresence presence, BleStatus ble,
                                  core::Instant<core::ms> now) noexcept
{
    const bool stranded =
        presence == CredentialPresence::Missing && offersNoWay(ble);
    if (stranded && now - start_ >= kNoCredentialsSafeDelay) {
        verdict_ = NoCredentialsVerdict::GoToSafe;
    }
}

// uses-cert: stamp GOLD D9C1-2104-4F58-217B
NoCredentialsVerdict NoCredentialsPolicy::verdict() const noexcept
{
    return verdict_;
}

}  // namespace boot
