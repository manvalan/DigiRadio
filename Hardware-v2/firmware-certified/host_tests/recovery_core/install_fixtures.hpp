// uses-cert: stamp-file GOLD E212-F46B-8607-466B
/// @file
/// Values shared by the tests of the installer.
#pragma once

#include "recovery/board_facts.hpp"
#include "recovery/digest_hex.hpp"
#include "recovery/install_record.hpp"
#include "recovery_test_constants.hpp"

namespace recovery_test {

/// The digest of the offered image.
// uses-cert: stamp GOLD F765-0773-F448-70DC
inline core::Sha256Digest offeredDigest()
{
    return recovery::digestFromHex(kDigestHex).value();
}

/// The digest of another image.
// uses-cert: stamp GOLD 0E74-CEBC-AB60-C211
inline core::Sha256Digest otherDigest()
{
    return recovery::digestFromHex(kOtherDigestHex).value();
}

/// A board that lets the installation start.
// uses-cert: stamp GOLD 5BD9-EEB1-3B5C-0184
inline recovery::BoardFacts readyBoard()
{
    return {recovery::ImageTrust::Confirmed,  recovery::ListeningHour::Closed,
            recovery::OtaGate::Idle,          recovery::AnalogSection::Off,
            recovery::PowerSupply::Sufficient, recovery::NetworkLink::Up,
            recovery::SafeSwitch::None};
}

/// A record of this digest after this many tries.
// uses-cert: stamp GOLD 8D7F-82C7-D278-CBDE
inline recovery::InstallRecord recordOf(const core::Sha256Digest& digest,
                                        std::uint8_t tries,
                                        recovery::InstallStage stage)
{
    return {digest, recovery::InstallAttempts::make(tries).value(), stage};
}

}  // namespace recovery_test
