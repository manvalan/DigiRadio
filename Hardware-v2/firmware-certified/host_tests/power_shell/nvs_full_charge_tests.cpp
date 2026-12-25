// uses-cert: stamp-file GOLD 86D9-7136-42B1-4DE8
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
// uses-cert: stamp GOLD CF69-76F5-198D-0E9A
struct StoreRig {
    /// The full charge of 91 %.
    // uses-cert: stamp GOLD 373C-8348-5419-9E52
    [[nodiscard]] static power::FullCharge full()
    {
        return *power::FullCharge::make(
            power::StateOfCharge{power_test::kStored91});
    }

    boot_shell_test::FakeEspNvsApi nvs;
    NvsFullCharge store{nvs};
};

}  // namespace

// uses-cert: stamp GOLD 446E-A59B-2181-64CC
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

// uses-cert: stamp GOLD D0BB-70C3-2865-A342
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

// uses-cert: stamp GOLD 6DEF-F69C-41AF-1742
TEST(NvsFullCharge, AnUnreadableStorageGivesNothing)
{
    StoreRig rig;
    rig.nvs.state.faults.open = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.load().has_value());
    EXPECT_FALSE(rig.store.save(StoreRig::full()).has_value());
}

// uses-cert: stamp GOLD 5124-830D-43FD-DC55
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
