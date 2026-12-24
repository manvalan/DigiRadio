// uses-cert: stamp-file GOLD FDCE-B1BD-590D-F1E2
/// @file
/// Host tests of the cause of the last shutdown stored in NVS.

#include <string>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "fake_esp_nvs_api.hpp"
#include "power_shell/nvs_shutdown_record.hpp"

namespace {

using platform::PlatformError;
using power::ShutdownCause;
using power_shell::NvsShutdownRecord;

/// Where the cause lives in the fake.
const std::string kStoredKey{"platform/shutdown_why"};

/// A record over the fake NVS.
// uses-cert: stamp GOLD E8C4-8072-6928-4F40
struct RecordRig {
    boot_shell_test::FakeEspNvsApi nvs;
    NvsShutdownRecord record{nvs};
};

}  // namespace

// uses-cert: stamp GOLD E8B1-3B82-F21C-B558
TEST(NvsShutdownRecord, NothingStoredIsNoneAndWritesNothing)
{
    RecordRig rig;
    EXPECT_TRUE(rig.record.load().has_value());
    EXPECT_EQ(rig.record.last(), ShutdownCause::None);
    EXPECT_EQ(rig.nvs.state.counts.writes, 0);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 1903-F699-619E-DEC5
TEST(NvsShutdownRecord, TheCauseIsToldForOneStartOnly)
{
    RecordRig rig;
    ASSERT_TRUE(rig.record.record(ShutdownCause::BatteryCritical));
    EXPECT_EQ(rig.nvs.state.stored[kStoredKey],
              power_shell::kStoredBatteryShutdown);
    NvsShutdownRecord next{rig.nvs};
    ASSERT_TRUE(next.load().has_value());
    EXPECT_EQ(next.last(), ShutdownCause::BatteryCritical);
    EXPECT_EQ(rig.nvs.state.stored[kStoredKey],
              power_shell::kStoredNoShutdown);
    NvsShutdownRecord after{rig.nvs};
    ASSERT_TRUE(after.load().has_value());
    EXPECT_EQ(after.last(), ShutdownCause::None);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD D113-FE69-D64B-C569
TEST(NvsShutdownRecord, StorageAndUnknownBytes)
{
    EXPECT_EQ(power_shell::causeOf(power_shell::kStoredStorageShutdown),
              ShutdownCause::Storage);
    EXPECT_EQ(power_shell::causeOf(power_shell::kStoredStorageShutdown + 1),
              ShutdownCause::None);
    EXPECT_EQ(power_shell::storedValueOf(ShutdownCause::Storage),
              power_shell::kStoredStorageShutdown);
}

// uses-cert: stamp GOLD F19B-4885-7FE1-A5AF
TEST(NvsShutdownRecord, AFailingStorageIsReported)
{
    RecordRig rig;
    rig.nvs.state.faults.commit = boot_shell::kEspFail;
    EXPECT_EQ(rig.record.record(ShutdownCause::BatteryCritical).error(),
              PlatformError::Driver);
    rig.nvs.state.faults.open = boot_shell::kEspFail;
    EXPECT_EQ(rig.record.load().error(), PlatformError::Driver);
    EXPECT_EQ(rig.record.last(), ShutdownCause::None);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}
