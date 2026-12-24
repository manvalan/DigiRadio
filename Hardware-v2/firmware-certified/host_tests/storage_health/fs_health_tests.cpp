// uses-cert: stamp-file GOLD 2639-8832-86C7-DEDA
/// @file
/// Host tests of what the filesystem shows in health and diag, and of the
/// adapters to the update state and to the HTTP port.

#include <array>
#include <string>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_file_io.hpp"
#include "service_layers.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "boot/health_section_constants.hpp"
#include "storage/fs_worker.hpp"
#include "storage_health/boot_ota_state.hpp"
#include "storage_health/fs_control.hpp"
#include "storage_health/fs_diag_check.hpp"
#include "storage_health/fs_health_section.hpp"
#include "storage_test_constants.hpp"

namespace {

using api::CheckOutcome;
using storage::FsReason;
using storage::FsSnapshot;
using storage::FsState;
using storage::U3Probe;

/// The fakes under the service.
// uses-cert: stamp GOLD ECA1-E81E-E4AF-FCD0
struct Fakes {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::FakeFsJobQueue jobs;
};

/// The service over fakes.
// uses-cert: stamp GOLD D563-B559-F462-8D2D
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

    storage_test::ServiceLayers layers{volume, io};
    storage::FsService service{
        {.mount = layers.mount, .files = layers.files,
         .volume = volume, .io = io, .ota = ota,
         .jobs = jobs, .access = layers.access}};
    storage_health::FsDiagCheck check{service};
};

// uses-cert: stamp GOLD 110C-68CD-9612-0575
TEST(FsHealth, ShowsAMountedVolume)
{
    Rig rig;
    rig.boot(storage_test::kGd25q128Answer);
    const storage_health::FsHealthSection section{rig.service};
    EXPECT_EQ(section.name().text(), "fs");
    EXPECT_EQ(section.renderValue().value().text(),
              R"({"target":"external","state":"mounted","reason":"none",)"
              R"("u3":"c84018","total_bytes":16777216,"used_bytes":8192})");
}

// uses-cert: stamp GOLD 3AAA-2BD1-71E5-DF81
TEST(FsHealth, ShowsNullBeforeTheFirstStep)
{
    const Rig rig;
    const storage_health::FsHealthSection section{rig.service};
    EXPECT_EQ(section.renderValue().value().text(),
              R"({"target":"none","state":"starting","reason":"not_run",)"
              R"("u3":null,"total_bytes":null,"used_bytes":null})");
}

// uses-cert: stamp GOLD 1FEA-46AA-D58B-F1EB
TEST(FsHealth, NamesEveryReasonAndStateWithinTheLimit)
{
    const std::array reasons{"none", "not_run", "unknown_part", "wrong_part",
                             "absent", "read_failed", "busy",
                             "mount_failed", "format_failed"};
    for (std::size_t i = 0; i < reasons.size(); ++i) {
        FsSnapshot snapshot;
        snapshot.state = FsState::Formatting;
        snapshot.diag.reason = static_cast<FsReason>(i);
        const std::string json = storage_health::renderFsMember(snapshot);
        EXPECT_NE(json.find('"' + std::string{reasons[i]} + '"'),
                  std::string::npos) << json;
        EXPECT_LE(json.size(), boot::kMaxHealthSectionBytes);
    }
}

// uses-cert: stamp GOLD 0EC8-6E12-6794-87ED
TEST(FsDiagCheckTest, IsNotRunUntilAStepLooked)
{
    const Rig rig;
    const api::DiagCheck got = rig.check.read();
    EXPECT_EQ(got.name, "filesystem");
    EXPECT_EQ(got.outcome, CheckOutcome::NotRun);
}

// uses-cert: stamp GOLD FDC3-BA3E-489D-ACC7
TEST(FsDiagCheckTest, PassesOnlyWhenMounted)
{
    Rig rig;
    rig.boot(storage_test::kGd25q128Answer);
    EXPECT_EQ(rig.check.read().outcome, CheckOutcome::MeasuredOk);
    Rig stranger;
    stranger.boot(storage_test::kStrangerAnswer);
    EXPECT_EQ(stranger.check.read().outcome, CheckOutcome::MeasuredFailed);
    EXPECT_EQ(stranger.check.read().detail, "unknown_part");
}

// uses-cert: stamp GOLD 97D9-8607-A778-A2AC
TEST(FsDiagCheckTest, IsNotRunWhileFormatting)
{
    FsSnapshot snapshot;
    snapshot.state = FsState::Formatting;
    snapshot.diag.reason = FsReason::MountFailed;
    EXPECT_EQ(storage_health::fsDiagOf(snapshot).outcome,
              CheckOutcome::NotRun);
}

// uses-cert: stamp GOLD C664-D432-4E53-49DE
TEST(FsDiagCheckTest, IsNotRunWhileABlankPartIsFormatted)
{
    Rig rig;
    rig.volume.look.result = storage::FsContent::Blank;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.volume.duringFormat = [&rig] {
        EXPECT_EQ(rig.check.read().outcome, CheckOutcome::NotRun);
        rig.volume.mountResult = {};
    };
    rig.boot(storage_test::kGd25q128Answer);
    EXPECT_EQ(rig.check.read().outcome, CheckOutcome::MeasuredOk);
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

}  // namespace
