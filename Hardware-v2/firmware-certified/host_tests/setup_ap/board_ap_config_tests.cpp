// uses-cert: stamp-file GOLD 1875-2464-1E88-4E66
/// @file
/// The configuration of the access point of a board.

#include <gtest/gtest.h>

#include "ap_test_constants.hpp"
#include "fake_board_ap_secret.hpp"
#include "setup_ap/board_ap_config.hpp"

namespace {

using setup_ap::ApError;
using setup_ap::BoardApConfig;
using namespace setup_ap_test;

/// A record and the configuration read from it.
// uses-cert: stamp GOLD D013-788C-0A27-5E48
struct ConfigRig {
    FakeBoardApSecret record;
    BoardApConfig source{record, core::MacAddress(kMac)};
};

// uses-cert: stamp GOLD F65D-EB33-40EA-C7C3
TEST(BoardApConfigTest, GivesTheNameAndThePassphraseOfTheBoard)
{
    ConfigRig rig;
    rig.record.stored = kShortestPassphrase;
    const auto config = rig.source.config();
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->ssid.text(), "DigiRadio-CC4D");
    EXPECT_EQ(config->passphrase.secret().view(), kShortestPassphrase);
}

// uses-cert: stamp GOLD A4EE-A2B7-27BF-F58E
TEST(BoardApConfigTest, HasNoConfigurationWithoutARecord)
{
    const ConfigRig rig;
    const auto config = rig.source.config();
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), ApError::NoSecret);
}

// uses-cert: stamp GOLD F7FD-FAD0-36F8-6095
TEST(BoardApConfigTest, HasNoConfigurationWithAShortPassphrase)
{
    ConfigRig rig;
    rig.record.stored = kTooShortPassphrase;
    const auto config = rig.source.config();
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), ApError::NoSecret);
}

}  // namespace
