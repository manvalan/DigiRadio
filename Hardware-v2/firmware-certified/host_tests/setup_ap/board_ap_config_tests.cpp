// uses-cert: stamp-file GOLD 82A7-D1A7-9D7F-A6E4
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
// uses-cert: stamp GOLD 24E0-D492-AB66-8F39
struct ConfigRig {
    ble_maint_test::FakeBoardApSecret record;
    BoardApConfig source{record, core::MacAddress(kMac)};
};

// uses-cert: stamp GOLD 9194-D756-1279-654E
TEST(BoardApConfigTest, GivesTheNameAndThePassphraseOfTheBoard)
{
    ConfigRig rig;
    rig.record.held = kBoardPassphrase;
    const auto config = rig.source.config();
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->ssid.text(), "DigiRadio-CC4D");
    EXPECT_EQ(config->passphrase.secret().view(), kBoardPassphrase);
}

// uses-cert: stamp GOLD EE13-3C35-FAB1-696D
TEST(BoardApConfigTest, HasNoConfigurationWithoutARecord)
{
    const ConfigRig rig;
    const auto config = rig.source.config();
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), ApError::NoSecret);
}

// uses-cert: stamp GOLD BD70-2ABB-EAD1-CC0C
TEST(BoardApConfigTest, HasNoConfigurationWithABrokenRecord)
{
    ConfigRig rig;
    rig.record.held = kTooShortPassphrase;
    const auto config = rig.source.config();
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), ApError::NoSecret);
}

// uses-cert: stamp GOLD E781-A084-2C3D-6E9A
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
