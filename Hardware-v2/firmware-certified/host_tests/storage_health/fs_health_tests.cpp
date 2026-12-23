// uses-cert: stamp-file GOLD 6506-E777-38B0-14F5
/// @file
/// Host tests of what the filesystem shows in health and diag, and of the
/// adapters to the update state and to the HTTP port.

#include <array>
#include <string>

#include <gtest/gtest.h>

#include "stepped_clock.hpp"
#include "command_key_for_tests.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "boot/health_section_constants.hpp"
#include "diag_fakes.hpp"
#include "storage/fs_worker.hpp"
#include "storage_health/boot_ota_state.hpp"
#include "storage_health/fs_control.hpp"
#include "storage_health/fs_diag_check.hpp"
#include "storage_health/fs_health_section.hpp"
#include "storage_health/fs_task_gauges.hpp"
#include "fs_timing_test_constants.hpp"
#include "storage_test_constants.hpp"

namespace {

using diag::Outcome;
using storage::FsReason;
using storage::FsSnapshot;
using storage::FsState;
using storage::U3Probe;

/// A gauge that answers what the test set.
// uses-cert: stamp GOLD 2924-3D81-BE28-88A3
class SetGauge final : public storage::IStackGauge {
public:
    // uses-cert: stamp GOLD 6A05-63F1-5BDC-332A
    [[nodiscard]] core::Size<core::bytes> ownLeastFree() const override
    {
        return left;
    }

    core::Size<core::bytes> left{storage_test::kFsStackFree};
};

/// The fakes under the service.
// uses-cert: stamp GOLD 9B67-A80D-859F-A87D
struct Fakes {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::FakeFsJobQueue jobs;
    storage_test::Timing timing;
};

/// The service over fakes.
// uses-cert: stamp GOLD EAA4-65A2-50B7-A9F8
struct Rig : Fakes {
    // uses-cert: stamp GOLD 190D-2D44-FFC9-1579
    Rig()
    {
        volume.usageResult = storage::FsUsage::make(
            storage_test::kVolumeTotal, storage_test::kVolumeUsed).value();
    }

    // uses-cert: stamp GOLD D3A1-58C8-E00C-E53A
    void boot(const std::array<std::uint8_t, storage::kJedecIdBytes>& answer)
    {
        service.start(U3Probe::read(storage::parseJedecId(answer)));
        (void)service.step();
        work();
    }

    /// One round of the fs task.
    // uses-cert: stamp GOLD E5E3-B205-01AC-0542
    void work()
    {
        storage::FsWorker{jobs, service}.tick(
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    storage::FsMount mount{volume};
    storage::FileStore files{io, volume};
    storage::FsService service{{.mount = mount, .files = files,
                                .volume = volume, .io = io, .ota = ota,
                                .jobs = jobs,
                                .timing = timing.recorder}};
    diag_test::FakeClock time;
    storage_health::FsDiagCheck check{service, time};
};

// uses-cert: stamp GOLD EA61-7899-21CB-8194
TEST(FsHealth, ShowsAMountedVolume)
{
    Rig rig;
    rig.boot(storage_test::kGd25q128Answer);
    const storage_health::FsHealthSection section{rig.service};
    EXPECT_EQ(section.name().text(), "fs");
    EXPECT_EQ(section.renderValue().value().text(),
              R"({"target":"external","state":"mounted","reason":"none",)"
              R"("u3":"c84018","total_bytes":16777216,"used_bytes":8192,)"
              R"("format_ms":null,"block_max_ms":null,"tail_ms":null,)"
              R"("mount_ms":null,"fs_silence_max_ms":null,)"
              R"("stack_min_free_fs":null,"stack_min_free_svc":null})");
}

// uses-cert: stamp GOLD DE63-F266-CBF5-8DBF
TEST(FsHealth, ShowsNullBeforeTheFirstStep)
{
    const Rig rig;
    const storage_health::FsHealthSection section{rig.service};
    EXPECT_EQ(section.renderValue().value().text(),
              R"({"target":"none","state":"starting","reason":"not_run",)"
              R"("u3":null,"total_bytes":null,"used_bytes":null,)"
              R"("format_ms":null,"block_max_ms":null,"tail_ms":null,)"
              R"("mount_ms":null,"fs_silence_max_ms":null,)"
              R"("stack_min_free_fs":null,"stack_min_free_svc":null})");
}

// uses-cert: stamp GOLD DC74-A9FF-0F49-64D6
TEST(FsHealth, NamesEveryReasonAndStateWithinTheLimit)
{
    const std::array reasons{"none", "not_run", "unknown_part", "wrong_part",
                             "absent", "read_failed", "busy",
                             "mount_failed", "format_failed"};
    for (std::size_t i = 0; i < reasons.size(); ++i) {
        FsSnapshot snapshot;
        snapshot.state = FsState::Formatting;
        snapshot.diag.reason = static_cast<FsReason>(i);
        const std::string json = storage_health::renderFsMember(snapshot, {});
        EXPECT_NE(json.find('"' + std::string{reasons[i]} + '"'),
                  std::string::npos) << json;
        EXPECT_LE(json.size(), boot::kMaxHealthSectionBytes);
    }
}

// uses-cert: stamp GOLD 50A6-3F4D-DC89-B470
TEST(FsDiagCheckTest, IsNotRunUntilAStepLooked)
{
    const Rig rig;
    const diag::Reading got = rig.check.read();
    EXPECT_EQ(got.outcome, Outcome::NotRun);
    EXPECT_STREQ(got.detail.data(), "not_run");
}

// uses-cert: stamp GOLD D4C4-56EA-7BA8-ED22
TEST(FsDiagCheckTest, PassesOnlyWhenMountedAndCarriesTheInstant)
{
    Rig rig;
    rig.boot(storage_test::kGd25q128Answer);
    rig.time.uptime = storage_test::kShownMount.value();
    EXPECT_EQ(rig.check.read().outcome, Outcome::Passed);
    EXPECT_EQ(rig.check.read().takenAtMs,
              storage_test::kShownMount.value());
    Rig stranger;
    stranger.boot(storage_test::kStrangerAnswer);
    EXPECT_EQ(stranger.check.read().outcome, Outcome::Failed);
    EXPECT_STREQ(stranger.check.read().detail.data(), "unknown_part");
}

/// Every state and reason, as the check answers them.
// uses-cert: stamp GOLD 8CC5-1AEB-520F-C618
TEST(FsDiagCheckTest, MapsEveryStateOfTheSnapshot)
{
    const core::Instant<core::ms> now{core::Delay<core::ms>{0}};
    FsSnapshot snapshot;
    snapshot.diag.reason = FsReason::MountFailed;
    snapshot.state = FsState::Formatting;
    const auto formatting = storage_health::fsReadingOf(snapshot, now);
    EXPECT_EQ(formatting.outcome, Outcome::NotRun);
    EXPECT_STREQ(formatting.detail.data(), "formatting");
    snapshot.state = FsState::Unavailable;
    const auto missing = storage_health::fsReadingOf(snapshot, now);
    EXPECT_EQ(missing.outcome, Outcome::Failed);
    EXPECT_STREQ(missing.detail.data(), "mount_failed");
}

// uses-cert: stamp GOLD 0A1D-0218-1D33-6D4C
TEST(FsDiagCheckTest, IsNotRunWhileABlankPartIsFormatted)
{
    Rig rig;
    rig.volume.look.result = storage::FsContent::Blank;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.volume.duringFormat = [&rig] {
        EXPECT_EQ(rig.check.read().outcome, Outcome::NotRun);
        rig.volume.mountResult = {};
    };
    rig.boot(storage_test::kGd25q128Answer);
    EXPECT_EQ(rig.check.read().outcome, Outcome::Passed);
}

/// An update state that the test sets.
// uses-cert: stamp GOLD 4CB6-DB22-873E-510C
class FakeBootOta final : public boot::IOtaState {
public:
    // uses-cert: stamp GOLD C7B5-6DE7-8FE2-4995
    [[nodiscard]] bool inProgress() const override { return running; }
    bool running = false;
};

// uses-cert: stamp GOLD A8A9-8C2A-25D1-C54F
TEST(BootOtaStateTest, FollowsTheBootFlag)
{
    FakeBootOta boot;
    const storage_health::BootOtaState state{boot};
    EXPECT_EQ(state.activity(), storage::OtaActivity::Idle);
    boot.running = true;
    EXPECT_EQ(state.activity(), storage::OtaActivity::Running);
}

// uses-cert: stamp GOLD 67F8-CAD5-8869-2273
TEST(FsControlTest, MapsTheRefusalsToPortFailures)
{
    const auto command = platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Http);
    Rig rig;
    storage_health::FsControl control{rig.service};
    EXPECT_EQ(control.requestFormat(command).error(),
              api::PortFailure::Unavailable);
    rig.boot(storage_test::kGd25q128Answer);
    EXPECT_EQ(control.requestFormat(command).error(),
              api::PortFailure::Rejected);
}

// uses-cert: stamp GOLD 4BD0-CAFF-B326-FC29
TEST(FsControlTest, TakesTheFormatOfAMissingVolume)
{
    const auto command = platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Http);
    Rig rig;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(storage_test::kGd25q128Answer);
    storage_health::FsControl control{rig.service};
    EXPECT_TRUE(control.requestFormat(command));
}

/// The gauges over a monitor and two marks.
// uses-cert: stamp GOLD 64B3-BDD5-621E-6BA1
struct Gauged {
    boot::HeartbeatMonitor monitor;
    storage::StackMark fsTask;
    storage::StackMark services;
    storage_health::FsTaskGauges gauges{monitor, {fsTask, services}};
};

// uses-cert: stamp GOLD 6DA5-D4CC-7CDD-FC1D
TEST(FsTaskGaugesTest, NothingIsMeasuredBeforeTheTasksRun)
{
    const Gauged rig;
    const storage_health::FsTaskFigures none = rig.gauges.read();
    EXPECT_FALSE(none.silenceMax);
    EXPECT_FALSE(none.stackFreeFs);
    EXPECT_FALSE(none.stackFreeServices);
}

// uses-cert: stamp GOLD 4ED0-F1BE-D6A5-3665
TEST(FsTaskGaugesTest, TakesTheStacksFromTheSeamAndTheSilenceFromTheMonitor)
{
    Gauged rig;
    SetGauge gauge;
    rig.fsTask.sample(gauge);
    gauge.left = storage_test::kServicesStackFree;
    rig.services.sample(gauge);
    const core::Instant<core::ms> start{core::Delay<core::ms>{0}};
    const core::Delay<core::ms> gap{storage_test::kSlowBlockMs};
    ASSERT_TRUE(rig.monitor.registerTask(boot::TaskId::Fs, start));
    ASSERT_TRUE(rig.monitor.beat(boot::TaskId::Fs, start + gap));
    const storage_health::FsTaskFigures got = rig.gauges.read();
    EXPECT_EQ(got.silenceMax, gap);
    EXPECT_EQ(got.stackFreeFs, storage_test::kFsStackFree);
    EXPECT_EQ(got.stackFreeServices, storage_test::kServicesStackFree);
}

// uses-cert: stamp GOLD E55E-3AE1-D21C-88B6
TEST(FsHealth, ShowsEveryMeasure)
{
    FsSnapshot snapshot;
    snapshot.timings = {
        storage_test::kShownFormat, storage_test::kShownBlock,
        storage_test::kShownTail, storage_test::kShownMount};
    const storage_health::FsTaskFigures figures{
        storage_test::kShownSilence, storage_test::kFsStackFree,
        storage_test::kServicesStackFree};
    const std::string json =
        storage_health::renderFsMember(snapshot, figures);
    constexpr std::string_view kShown =
        R"("format_ms":1050000,"block_max_ms":4110,"tail_ms":900,)"
        R"("mount_ms":700,"fs_silence_max_ms":4220,)"
        R"("stack_min_free_fs":1500,"stack_min_free_svc":2600})";
    EXPECT_NE(json.find(kShown), std::string::npos) << json;
}

// uses-cert: stamp GOLD 5D45-87B1-0F3D-3C41
TEST(FsHealth, FitsTheSectionWithTheLargestFigures)
{
    const core::Delay<core::ms> most{std::numeric_limits<std::int64_t>::max()};
    const core::Size<core::bytes> room{
        std::numeric_limits<std::uint32_t>::max()};
    FsSnapshot snapshot;
    snapshot.state = FsState::Unavailable;
    snapshot.diag.target = storage::FsTarget::ExternalFlash;
    snapshot.diag.reason = FsReason::FormatFailed;
    snapshot.diag.readId =
        storage::parseJedecId(storage_test::kGd25q128Answer);
    snapshot.usage = storage::FsUsage::make(room, room).value();
    snapshot.timings = {most, most, most, most};
    const std::string json =
        storage_health::renderFsMember(snapshot, {most, room, room});
    EXPECT_LE(json.size(), boot::kMaxHealthSectionBytes) << json;
}

}  // namespace
