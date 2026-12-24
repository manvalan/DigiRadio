// uses-cert: stamp-file GOLD A7D0-2550-EF81-B922
/// @file
/// Host tests of the full charge in NVS.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "fake_esp_nvs_api.hpp"
#include "power_shell/nvs_full_charge.hpp"
#include "power_shell_test_constants.hpp"

namespace {

using power_shell::NvsFullCharge;

/// Where the value lives in the fake.
const std::string kStoredKey{"platform/full_soc"};

/// A store over the fake NVS.
// uses-cert: stamp GOLD F10D-EA56-4B69-8B80
struct StoreRig {
    /// The full charge of 91 %.
    // uses-cert: stamp GOLD 1908-5CBA-E552-90F5
    [[nodiscard]] static power::FullCharge full()
    {
        return *power::FullCharge::make(
            power::StateOfCharge{power_test::kStored91});
    }

    boot_shell_test::FakeEspNvsApi nvs;
    NvsFullCharge store{nvs};
};

}  // namespace

// uses-cert: stamp GOLD 0A66-858B-02D9-32E0
TEST(NvsFullCharge, ReadsBackWhatItStoredAfterARestart)
{
    StoreRig rig;
    EXPECT_FALSE(rig.store.load().has_value());
    ASSERT_TRUE(rig.store.save(StoreRig::full()).has_value());
    NvsFullCharge next{rig.nvs};
    EXPECT_EQ(next.load(), StoreRig::full());
    EXPECT_EQ(rig.nvs.state.blobs.commits, 1);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD EFA3-FA5D-CB86-787D
TEST(NvsFullCharge, IgnoresAStoredValueItCannotBe)
{
    StoreRig rig;
    for (const auto& bytes :
         {power_test::kStoredOutOfRange, power_test::kStoredTooWide,
          power_test::kStoredShort}) {
        rig.nvs.state.blobs.values[kStoredKey] = bytes;
        EXPECT_FALSE(rig.store.load().has_value());
    }
}

// uses-cert: stamp GOLD 657B-9191-56DE-97E0
TEST(NvsFullCharge, AnUnreadableStorageGivesNothing)
{
    StoreRig rig;
    rig.nvs.state.faults.open = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.load().has_value());
    EXPECT_FALSE(rig.store.save(StoreRig::full()).has_value());
}

// uses-cert: stamp GOLD 07EF-4FE7-ED22-2251
TEST(NvsFullCharge, AFailedWriteOrCommitIsReported)
{
    StoreRig rig;
    rig.nvs.state.faults.setBlob = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.save(StoreRig::full()).has_value());
    rig.nvs.state.faults.setBlob = {};
    rig.nvs.state.faults.commit = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.save(StoreRig::full()).has_value());
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}
