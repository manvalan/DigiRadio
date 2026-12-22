// uses-cert: stamp-file GOLD 9258-CD93-9619-BE47
/// @file
/// The rule of the board without credentials.

#include "boot/no_credentials_policy.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

namespace {

/// True when the BLE has been checked and offers no way into the board. A
/// stack that failed is retried first: it offers no way only once it is down.
// uses-cert: stamp GOLD F997-951D-FCA8-7113
bool offersNoWay(BleStatus ble, BleFailureCount failures) noexcept
{
    if (ble == BleStatus::TransportFailed) {
        return failures >= kBleDownAfterFailures;
    }
    return ble != BleStatus::NotStarted && ble != BleStatus::Running &&
           ble != BleStatus::Locked;
}

}  // namespace

// uses-cert: stamp GOLD DB28-33E9-B89E-0862
NoCredentialsPolicy::NoCredentialsPolicy(core::Instant<core::ms> start) noexcept
    : start_(start)
{
}

// uses-cert: stamp GOLD 05E1-9628-596F-95C8
void NoCredentialsPolicy::observe(CredentialPresence presence, BleStatus ble,
                                  BleFailureCount failures,
                                  core::Instant<core::ms> now) noexcept
{
    const bool stranded =
        presence == CredentialPresence::Missing && offersNoWay(ble, failures);
    if (stranded && now - start_ >= kNoCredentialsSafeDelay) {
        verdict_ = NoCredentialsVerdict::GoToSafe;
    }
}

// uses-cert: stamp GOLD AF4E-DF57-5EA0-E7CA
NoCredentialsVerdict NoCredentialsPolicy::verdict() const noexcept
{
    return verdict_;
}

}  // namespace boot
