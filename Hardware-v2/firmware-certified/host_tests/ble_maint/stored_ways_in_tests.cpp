// uses-cert: stamp-file GOLD 91FF-D6F7-CA34-B898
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
// uses-cert: stamp GOLD CA8B-0E4F-41AE-09A2
class StoredWaysInTest : public ::testing::Test {
protected:
    ble_maint_test::PasswordRig rig_;
    ble_maint::StoredWaysIn ways_{rig_.store, rig_.board.apSecret};
};

}  // namespace

// uses-cert: stamp GOLD 4563-5866-FA3D-075B
TEST_F(StoredWaysInTest, AnEmptyBoardHasNoWayIn)
{
    EXPECT_EQ(ways_.look(), WaysIn::None);
}

// uses-cert: stamp GOLD EB93-A0F8-4500-A4C6
TEST_F(StoredWaysInTest, TheBlePasswordAloneIsAWayIn)
{
    rig_.installPassword(kPassword);

    EXPECT_EQ(ways_.look(), WaysIn::Some);
}

// uses-cert: stamp GOLD 4F24-E03D-6151-25AB
TEST_F(StoredWaysInTest, TheAccessPointSecretAloneIsAWayIn)
{
    rig_.board.apSecret.held = kPassword;

    EXPECT_EQ(ways_.look(), WaysIn::Some);
}

/// Neither a corrupt or newer record nor a secret that breaks the rules lets
/// anyone in.
// uses-cert: stamp GOLD A198-8620-599A-0439
TEST_F(StoredWaysInTest, RecordsThatCannotBeUsedAreNoWayIn)
{
    rig_.board.apSecret.held = "short";
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    EXPECT_EQ(ways_.look(), WaysIn::None);

    rig_.store.failLoadWith(ble_maint::StoreError::NewerVersion);

    EXPECT_EQ(ways_.look(), WaysIn::None);
}

/// A store that cannot be read is not taken as an empty one.
// uses-cert: stamp GOLD 48AB-141E-5E41-7555
TEST_F(StoredWaysInTest, AnUnreadableStoreIsNotCalledMissing)
{
    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    EXPECT_EQ(ways_.look(), WaysIn::Some);

    rig_.store.loadWorks();
    rig_.board.apSecret.script.readFailure = ApSecretError::StoreUnavailable;

    EXPECT_EQ(ways_.look(), WaysIn::Some);
}
