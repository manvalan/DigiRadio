// uses-cert: stamp-file GOLD BEF0-7148-22F0-15DF
/// @file
/// Host tests of the stored ways into the board: the BLE password record and
/// the access point secret.

#include <gtest/gtest.h>

#include "ble_maint/stored_ways_in.hpp"
#include "password_endpoint_rig.hpp"

namespace {

using boot::ApSecretError;
using boot::WaysIn;

/// Plainly fake password.
constexpr char kPassword[] = "fake-first-password";

/// A rig with the ways in read over its two stores, both empty.
// uses-cert: stamp GOLD BF4A-9485-DD1D-6B02
class StoredWaysInTest : public ::testing::Test {
protected:
    ble_maint_test::PasswordRig rig_;
    ble_maint::StoredWaysIn ways_{rig_.store, rig_.board.apSecret};
};

}  // namespace

// uses-cert: stamp GOLD 6214-BF14-B87D-BF51
TEST_F(StoredWaysInTest, AnEmptyBoardHasNoWayIn)
{
    EXPECT_EQ(ways_.look(), WaysIn::None);
}

// uses-cert: stamp GOLD 74BC-EA1D-6762-0AE2
TEST_F(StoredWaysInTest, TheBlePasswordAloneIsAWayIn)
{
    rig_.installPassword(kPassword);

    EXPECT_EQ(ways_.look(), WaysIn::Some);
}

// uses-cert: stamp GOLD 1604-2C87-1679-E21A
TEST_F(StoredWaysInTest, TheAccessPointSecretAloneIsAWayIn)
{
    rig_.board.apSecret.held = kPassword;

    EXPECT_EQ(ways_.look(), WaysIn::Some);
}

/// Neither a corrupt or newer record nor a secret that breaks the rules lets
/// anyone in.
// uses-cert: stamp GOLD 1744-36A4-C2E0-4A25
TEST_F(StoredWaysInTest, RecordsThatCannotBeUsedAreNoWayIn)
{
    rig_.board.apSecret.held = "short";
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    EXPECT_EQ(ways_.look(), WaysIn::None);

    rig_.store.failLoadWith(ble_maint::StoreError::NewerVersion);

    EXPECT_EQ(ways_.look(), WaysIn::None);
}

/// A store that cannot be read is not taken as an empty one.
// uses-cert: stamp GOLD 8984-DFC0-F0B6-78F4
TEST_F(StoredWaysInTest, AnUnreadableStoreIsNotCalledMissing)
{
    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    EXPECT_EQ(ways_.look(), WaysIn::Some);

    rig_.store.loadWorks();
    rig_.board.apSecret.script.readFailure = ApSecretError::StoreUnavailable;

    EXPECT_EQ(ways_.look(), WaysIn::Some);
}
