// uses-cert: stamp-file GOLD 0391-F391-A50D-D025
/// @file
/// The configuration of the access point of a board.

#include <gtest/gtest.h>

#include "ap_test_constants.hpp"
#include "ble_maint/fake_board_ap_secret.hpp"
#include "setup_ap/board_ap_config.hpp"

namespace {

using setup_ap::ApError;
using setup_ap::BoardApConfig;
using namespace setup_ap_test;

/// A record and the configuration read from it.
// uses-cert: stamp GOLD B98B-2115-B8FD-AC76
struct ConfigRig {
    ble_maint_test::FakeBoardApSecret record;
    BoardApConfig source{record, core::MacAddress(kMac)};
};

// uses-cert: stamp GOLD 2169-F8FA-910E-6FEE
TEST(BoardApConfigTest, GivesTheNameAndThePassphraseOfTheBoard)
{
    ConfigRig rig;
    rig.record.held = kBoardPassphrase;
    const auto config = rig.source.config();
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->ssid.text(), "DigiRadio-CC4D");
    EXPECT_EQ(config->passphrase.secret().view(), kBoardPassphrase);
}

// uses-cert: stamp GOLD A4EE-A2B7-27BF-F58E
TEST(BoardApConfigTest, HasNoConfigurationWithoutARecord)
{
    const ConfigRig rig;
    const auto config = rig.source.config();
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), ApError::NoSecret);
}

// uses-cert: stamp GOLD 2959-ED72-556B-E7DC
TEST(BoardApConfigTest, HasNoConfigurationWithABrokenRecord)
{
    ConfigRig rig;
    rig.record.held = kTooShortPassphrase;
    const auto config = rig.source.config();
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), ApError::NoSecret);
}

// uses-cert: stamp GOLD 4076-2B12-B52C-BA08
TEST(BoardApConfigTest, HasNoConfigurationWhenTheStoreCannotBeRead)
{
    ConfigRig rig;
    rig.record.held = kBoardPassphrase;
    rig.record.script.readFailure = boot::ApSecretError::StoreUnavailable;
    const auto config = rig.source.config();
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), ApError::NoSecret);
}

}  // namespace
