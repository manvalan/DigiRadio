// uses-cert: stamp-file GOLD 3597-C9A0-31AE-0E5A
/// @file
/// Host tests of the shutdown trace in NVS.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "fake_esp_nvs_api.hpp"
#include "power/ship_mode.hpp"
#include "power_core_test_constants.hpp"
#include "power_shell/nvs_shutdown_trace.hpp"
#include "power_shell_test_constants.hpp"

namespace {

using power_shell::NvsShutdownTrace;

/// Where the trace lives in the fake.
const std::string kStoredKey{"platform/shutdown_trace"};

/// A store over the fake NVS.
// uses-cert: stamp GOLD CC31-D50B-3B33-7083
struct TraceRig {
    /// The full trace of the core tests.
    // uses-cert: stamp GOLD 1EC3-2ACE-26DD-7F61
    [[nodiscard]] static power::ShutdownTrace trace()
    {
        return *power::decodeTrace(power_test::kFullTraceBlob);
    }

    boot_shell_test::FakeEspNvsApi nvs;
    NvsShutdownTrace store{nvs};
};

}  // namespace

// uses-cert: stamp GOLD 7439-8BEB-F899-E2F4
TEST(NvsShutdownTrace, ReadsBackTheTraceAfterARestart)
{
    TraceRig rig;
    EXPECT_FALSE(rig.store.last().has_value());
    ASSERT_TRUE(rig.store.record(TraceRig::trace()).has_value());
    const NvsShutdownTrace next{rig.nvs};
    EXPECT_EQ(next.last(), TraceRig::trace());
    const std::vector<std::uint8_t> stored{power_test::kFullTraceBlob.begin(),
                                           power_test::kFullTraceBlob.end()};
    EXPECT_EQ(rig.nvs.state.blobs.values[kStoredKey], stored);
    EXPECT_EQ(rig.nvs.state.blobs.commits, 1);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD A69F-491D-4E6E-7E45
TEST(NvsShutdownTrace, AShortOrForeignBlobProvesNothing)
{
    TraceRig rig;
    // Seven good bytes would decode as a trace if the length were not
    // checked.
    rig.nvs.state.blobs.values[kStoredKey] = std::vector<std::uint8_t>(
        power_test::kFullTraceBlob.begin(),
        power_test::kFullTraceBlob.end() - 1);
    EXPECT_FALSE(rig.store.last().has_value());
    rig.nvs.state.blobs.values[kStoredKey] = std::vector<std::uint8_t>(
        power_test::kFullTraceBlob.size(), power_test::kErasedTraceByte);
    EXPECT_FALSE(rig.store.last().has_value());
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 7590-6A2B-8005-BF11
TEST(NvsShutdownTrace, AnUnreadableStorageGivesNothing)
{
    TraceRig rig;
    rig.nvs.state.faults.open = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.last().has_value());
    EXPECT_FALSE(rig.store.record(TraceRig::trace()).has_value());
}

// uses-cert: stamp GOLD 1531-7EED-8967-9BB9
TEST(NvsShutdownTrace, AFailedWriteOrCommitIsReported)
{
    TraceRig rig;
    rig.nvs.state.faults.setBlob = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.record(TraceRig::trace()).has_value());
    rig.nvs.state.faults.setBlob = {};
    rig.nvs.state.faults.commit = power_test::kNvsFailure;
    EXPECT_FALSE(rig.store.record(TraceRig::trace()).has_value());
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}
