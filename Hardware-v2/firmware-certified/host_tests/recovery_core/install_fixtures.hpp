// uses-cert: stamp-file GOLD 9A7A-C1E6-54B7-D272
/// @file
/// Values shared by the tests of the installer.
#pragma once

#include "recovery/board_facts.hpp"
#include "recovery/digest_hex.hpp"
#include "recovery/install_record.hpp"
#include "recovery_test_constants.hpp"

namespace recovery_test {

/// The digest of the offered image.
// uses-cert: stamp GOLD 1529-91DE-19FB-1EB0
inline core::Sha256Digest offeredDigest()
{
    return recovery::digestFromHex(kDigestHex).value();
}

/// The digest of another image.
// uses-cert: stamp GOLD 47BB-0791-3F76-DEFD
inline core::Sha256Digest otherDigest()
{
    return recovery::digestFromHex(kOtherDigestHex).value();
}

/// A board that lets the installation start.
// uses-cert: stamp GOLD B5F8-C378-E00E-F55F
inline recovery::BoardFacts readyBoard()
{
    return {recovery::ImageTrust::Confirmed,  recovery::ListeningHour::Closed,
            recovery::OtaGate::Idle,          recovery::AnalogSection::Off,
            recovery::PowerSupply::Sufficient, recovery::NetworkLink::Up,
            recovery::SafeSwitch::None};
}

/// A record of this digest after this many tries.
// uses-cert: stamp GOLD AFAA-A30B-6321-4B1D
inline recovery::InstallRecord recordOf(const core::Sha256Digest& digest,
                                        std::uint8_t tries,
                                        recovery::InstallStage stage)
{
    return {digest, recovery::InstallAttempts::make(tries).value(), stage};
}

}  // namespace recovery_test
