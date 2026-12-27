// uses-cert: stamp-file GOLD 7BD8-B061-5649-47A9
/// @file
/// Host tests of the reason of the return kept in NVS.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "fake_esp_nvs_api.hpp"
#include "power/sleep_constants.hpp"
#include "power_shell/nvs_retained_sleep.hpp"
#include "power_shell/power_shell_constants.hpp"
#include "power_shell_test_constants.hpp"

namespace {

using power_shell::NvsRetainedSleep;

/// Where the reason lives in the fake.
const std::string kStoredKey{"platform/sleep_return"};

/// Another key of the same namespace, which a clear must leave alone.
const std::string kNeighbourKey{"platform/full_soc"};

/// The words of a return after a failed prepare.
constexpr power::RetainedSleep kPrepareFailed{
    power::kSleepRetainedMagic,
    static_cast<std::uint8_t>(power::SleepReturn::PrepareFailed)};

/// A store over the fake NVS.
// uses-cert: stamp GOLD CEEE-CA66-D015-E4E7
struct StoreRig {
    /// The fake.
    boot_shell_test::FakeEspNvsApi nvs;
    /// The store under test.
    NvsRetainedSleep store{nvs};
};

/// Whether two sets of words are the same.
// uses-cert: stamp GOLD 270A-1343-DDA5-B8C9
bool same(const power::RetainedSleep& left, const power::RetainedSleep& right)
{
    return left.magic == right.magic && left.value == right.value;
}

}  // namespace

// uses-cert: stamp GOLD 0ADB-9007-7260-415E
TEST(NvsRetainedSleep, ReadsBackWhatItStoredAfterARestart)
{
    StoreRig rig;
    EXPECT_FALSE(rig.store.load());
    ASSERT_TRUE(rig.store.save(kPrepareFailed));

    NvsRetainedSleep next{rig.nvs};
    const auto kept = next.load();

    ASSERT_TRUE(kept);
    EXPECT_TRUE(same(*kept, kPrepareFailed));
    EXPECT_EQ(rig.nvs.state.blobs.values[kStoredKey].size(),
              power_shell::kSleepReturnBytes);
    EXPECT_EQ(rig.nvs.state.blobs.commits, 1);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 8EFA-3B3F-D86E-5993
TEST(NvsRetainedSleep, ABlobOfAnotherSizeIsNothing)
{
    StoreRig rig;
    rig.nvs.state.blobs.values[kStoredKey] =
        std::vector<std::uint8_t>(power_shell::kSleepReturnBytes - 1);
    EXPECT_FALSE(rig.store.load());

    rig.nvs.state.blobs.values[kStoredKey] =
        std::vector<std::uint8_t>(power_shell::kSleepReturnBytes + 1);
    EXPECT_FALSE(rig.store.load());
}

// uses-cert: stamp GOLD 7D4C-0806-225D-AE89
TEST(NvsRetainedSleep, AClearErasesOnlyItsKey)
{
    StoreRig rig;
    rig.nvs.state.blobs.values[kNeighbourKey] = {1};
    ASSERT_TRUE(rig.store.save(kPrepareFailed));

    EXPECT_TRUE(rig.store.clear());

    EXPECT_EQ(rig.nvs.state.blobs.values.count(kStoredKey), 0U);
    EXPECT_EQ(rig.nvs.state.blobs.values.count(kNeighbourKey), 1U);
    EXPECT_FALSE(NvsRetainedSleep{rig.nvs}.load());
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD C6D4-FA81-0A1F-A0B4
TEST(NvsRetainedSleep, ClearingAnAbsentKeyIsNoError)
{
    StoreRig rig;

    EXPECT_TRUE(rig.store.clear());
}

// uses-cert: stamp GOLD 80EE-60E4-6316-0157
TEST(NvsRetainedSleep, AFailureIsReportedAndClosesTheSession)
{
    StoreRig rig;
    rig.nvs.state.faults.setBlob = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.save(kPrepareFailed));
    rig.nvs.state.faults.setBlob = {};
    rig.nvs.state.faults.set = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.clear());
    rig.nvs.state.faults.open = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.load());

    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}
