// uses-cert: stamp-file GOLD DB47-B9C2-F65B-A981
/// @file
/// Host tests of what the filesystem shows in health and diag, and of the
/// adapters to the update state and to the HTTP port.

#include <array>
#include <string>

#include <gtest/gtest.h>

#include "../power_core/person_command.hpp"
#include "command_key_for_tests.hpp"
#include "fake_file_io.hpp"
#include "service_layers.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_format_window.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "boot/health_section_constants.hpp"
#include "storage/fs_worker.hpp"
#include "storage_health/boot_ota_state.hpp"
#include "storage_health/fs_control.hpp"
#include "storage_health/fs_diag_check.hpp"
#include "storage_health/fs_health_section.hpp"
#include "storage_health/late_fs_control.hpp"
#include "storage_test_constants.hpp"

namespace {

using api::CheckOutcome;
using storage::FsReason;
using storage::FsSnapshot;
using storage::FsState;
using storage::U3Probe;

/// The instant the health is read at.
constexpr core::Instant<core::ms> kReadAt{core::Delay<core::ms>{0}};

/// A clock that reads what the test sets.
// uses-cert: stamp GOLD CEB4-4D8B-CCD4-C9D8
class SetClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 0692-BDFF-CD73-2C29
    [[nodiscard]] core::Instant<core::ms> now() const override { return at; }

    /// The instant it reads.
    core::Instant<core::ms> at{kReadAt};
};

/// The fakes under the service.
// uses-cert: stamp GOLD 7810-E6AC-233B-0D07
struct Fakes {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::FakeFormatWindow window;
    storage_test::FakeFsJobQueue jobs;
};

/// The service over fakes.
// uses-cert: stamp GOLD CF8F-4CCE-4421-FB70
struct Rig : Fakes {
    // uses-cert: stamp GOLD 373A-34BE-54EF-8678
    Rig()
    {
        volume.usageResult = storage::FsUsage::make(
            storage_test::kVolumeTotal, storage_test::kVolumeUsed).value();
    }

    // uses-cert: stamp GOLD E9EC-0FDE-CAC0-BA6A
    void boot(const std::array<std::uint8_t, storage::kJedecIdBytes>& answer)
    {
        service.start(U3Probe::read(storage::parseJedecId(answer)));
        (void)service.step();
        work();
    }

    /// One round of the fs task.
    // uses-cert: stamp GOLD B516-EB72-9696-307B
    void work()
    {
        storage::FsWorker{jobs, service}.tick(
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    storage_test::ServiceLayers layers{volume, io};
    storage::FsService service{
        {.mount = layers.mount, .files = layers.files,
         .volume = volume, .io = io,
         .guards = {.ota = ota, .window = window}, .jobs = jobs,
         .access = layers.access}};
    storage_health::FsDiagCheck check{service};
};

// uses-cert: stamp GOLD BB5A-966A-3B65-C2C3
TEST(FsHealth, ShowsAMountedVolume)
{
    Rig rig;
    rig.boot(storage_test::kGd25q128Answer);
    const SetClock clock;
    const storage_health::FsHealthSection section{rig.service, clock};
    EXPECT_EQ(section.name().text(), "fs");
    EXPECT_EQ(section.renderValue().value().text(),
              R"({"target":"external","state":"mounted","reason":"none",)"
              R"("u3":"c84018","total_bytes":16777216,"used_bytes":8192,)"
              R"("format":null,"format_error":null,"id_age_s":null})");
}

// uses-cert: stamp GOLD F258-324B-7C20-DFC3
TEST(FsHealth, ShowsNullBeforeTheFirstStep)
{
    const Rig rig;
    const SetClock clock;
    const storage_health::FsHealthSection section{rig.service, clock};
    EXPECT_EQ(section.renderValue().value().text(),
              R"({"target":"none","state":"starting","reason":"not_run",)"
              R"("u3":null,"total_bytes":null,"used_bytes":null,)"
              R"("format":null,"format_error":null,"id_age_s":null})");
}

// uses-cert: stamp GOLD 3F30-B93E-2CD0-C25F
TEST(FsHealth, NamesEveryReasonAndStateWithinTheLimit)
{
    const std::array reasons{"none", "not_run", "unknown_part", "wrong_part",
                             "absent", "read_failed", "busy",
                             "mount_failed", "format_failed",
                             "blank_waiting", "format_interrupted"};
    for (std::size_t i = 0; i < reasons.size(); ++i) {
        FsSnapshot snapshot;
        snapshot.state = FsState::Formatting;
        snapshot.diag.reason = static_cast<FsReason>(i);
        const std::string json =
            storage_health::renderFsMember(snapshot, {.now = kReadAt});
        EXPECT_NE(json.find('"' + std::string{reasons[i]} + '"'),
                  std::string::npos) << json;
        EXPECT_LE(json.size(), boot::kMaxHealthSectionBytes);
    }
}

/// A running format shows its blocks and its seconds; before the first
/// block only the seconds.
// uses-cert: stamp GOLD 3BFD-D2C4-9004-8575
TEST(FsHealth, ShowsHowFarAFormatHasGone)
{
    FsSnapshot snapshot;
    snapshot.state = FsState::Formatting;
    snapshot.format.startedAt = kReadAt;
    const auto later = kReadAt + storage_test::kFormatSeenAfter;
    EXPECT_NE(storage_health::renderFsMember(snapshot, {.now = later}).find(
                  R"("format":{"done":null,"total":null,"elapsed_s":12})"),
              std::string::npos);
    snapshot.format.progress =
        storage::FormatProgress::make(storage_test::kBlocksSeen,
                                      storage_test::kBlocksInAll)
            .value();
    EXPECT_NE(storage_health::renderFsMember(snapshot, {.now = later}).find(
                  R"("format":{"done":3,"total":256,"elapsed_s":12})"),
              std::string::npos);
}

/// The three shapes a client reads: no format, a format at its first
/// instant, a format half way.
// uses-cert: stamp GOLD B571-4EDC-8BF7-5F7D
TEST(FsHealth, FixesTheThreeShapesOfTheFormat)
{
    FsSnapshot snapshot;
    snapshot.state = FsState::Formatting;
    const auto formatOf = [&snapshot] {
        const std::string json =
            storage_health::renderFsMember(snapshot, {.now = kReadAt});
        const auto from = json.find(R"("format":)");
        return json.substr(from, json.find(R"(,"format_error")") - from);
    };
    EXPECT_EQ(formatOf(), R"("format":null)");
    snapshot.format.startedAt = kReadAt;
    EXPECT_EQ(formatOf(),
              R"("format":{"done":null,"total":null,"elapsed_s":0})");
    snapshot.format.progress =
        storage::FormatProgress::make(storage_test::kBlocksInAll / 2,
                                      storage_test::kBlocksInAll)
            .value();
    EXPECT_EQ(formatOf(),
              R"("format":{"done":128,"total":256,"elapsed_s":0})");
}

/// A report left over without the Formatting state is not shown.
// uses-cert: stamp GOLD 8508-2300-DAFB-9737
TEST(FsHealth, ShowsNoFormatOutsideTheFormatting)
{
    FsSnapshot snapshot;
    snapshot.state = FsState::Unavailable;
    snapshot.format.startedAt = kReadAt;
    EXPECT_NE(storage_health::renderFsMember(snapshot, {.now = kReadAt})
                  .find(R"("format":null)"),
              std::string::npos);
}

// uses-cert: stamp GOLD 0681-AD79-DA3F-7630
TEST(FsDiagCheckTest, IsNotRunUntilAStepLooked)
{
    const Rig rig;
    const api::DiagCheck got = rig.check.read();
    EXPECT_EQ(got.name, "filesystem");
    EXPECT_EQ(got.outcome, CheckOutcome::NotRun);
}

// uses-cert: stamp GOLD BCB2-DC76-0ADF-90E0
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

/// The error of the last failed format and a task that did not start
/// are named with their words.
// uses-cert: stamp GOLD DC37-8C05-88D3-43BC
TEST(FsHealth, NamesAFailedFormatAndAFailedTask)
{
    FsSnapshot snapshot;
    snapshot.state = FsState::TaskFailed;
    snapshot.formatError = platform::PlatformError::OtaInProgress;
    const std::string json =
        storage_health::renderFsMember(snapshot, {.now = kReadAt});
    EXPECT_NE(json.find(R"("state":"task_failed")"), std::string::npos);
    EXPECT_NE(json.find(R"("format_error":"ota_in_progress")"),
              std::string::npos);
}

/// The age of the last ID is counted in whole seconds up to now.
// uses-cert: stamp GOLD 04E7-760A-6AD3-CAB1
TEST(FsHealth, ShowsTheAgeOfTheLastId)
{
    const FsSnapshot snapshot;
    const auto later = kReadAt + storage_test::kFormatSeenAfter;
    EXPECT_NE(storage_health::renderFsMember(
                  snapshot, {.now = later, .idReadAt = kReadAt})
                  .find(R"("id_age_s":12)"),
              std::string::npos);
}

/// A task that did not start fails the check with its own word.
// uses-cert: stamp GOLD CB5D-5429-73BD-ACFD
TEST(FsDiagCheckTest, FailsWhenTheTaskDidNotStart)
{
    Rig rig;
    rig.layers.access.markTaskFailed();
    EXPECT_EQ(rig.check.read().outcome, CheckOutcome::MeasuredFailed);
    EXPECT_EQ(rig.check.read().detail, "task_failed");
}

// uses-cert: stamp GOLD A939-EA65-0591-77DA
TEST(FsDiagCheckTest, IsNotRunWhileFormatting)
{
    FsSnapshot snapshot;
    snapshot.state = FsState::Formatting;
    snapshot.diag.reason = FsReason::MountFailed;
    EXPECT_EQ(storage_health::fsDiagOf(snapshot).outcome,
              CheckOutcome::NotRun);
}

// uses-cert: stamp GOLD 53AC-3438-9919-0D57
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
// uses-cert: stamp GOLD 645C-4944-AC6A-4F82
class FakeBootOta final : public boot::IOtaState {
public:
    // uses-cert: stamp GOLD 822D-AEFB-8474-BDB3
    [[nodiscard]] bool inProgress() const override { return running; }
    bool running = false;
};

// uses-cert: stamp GOLD 5C56-A3B8-458F-892C
TEST(BootOtaStateTest, FollowsTheBootFlag)
{
    FakeBootOta boot;
    const storage_health::BootOtaState state{boot};
    EXPECT_EQ(state.activity(), storage::OtaActivity::Idle);
    boot.running = true;
    EXPECT_EQ(state.activity(), storage::OtaActivity::Running);
}

// uses-cert: stamp GOLD 2A1E-253F-A5D0-B88E
TEST(FsControlTest, NamesEachRefusalOfTheService)
{
    const auto command = power_test::command();
    Rig rig;
    storage_health::FsControl control{rig.service};
    EXPECT_EQ(control.requestFormat(command).error(),
              api::FsFormatRefusal::Unavailable);
    rig.boot(storage_test::kGd25q128Answer);
    EXPECT_EQ(control.requestFormat(command).error(),
              api::FsFormatRefusal::VolumeMounted);
}

/// A second request, an update and a command that is not a person's are
/// each named.
// uses-cert: stamp GOLD A3C0-45D7-0823-ED61
TEST(FsControlTest, NamesARequestThatCannotRunNow)
{
    Rig rig;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(storage_test::kGd25q128Answer);
    storage_health::FsControl control{rig.service};
    const auto alarm = platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Alarm);
    EXPECT_EQ(control.requestFormat(alarm).error(),
              api::FsFormatRefusal::NotAPerson);
    rig.ota.running = true;
    EXPECT_EQ(control.requestFormat(power_test::command()).error(),
              api::FsFormatRefusal::OtaInProgress);
    rig.ota.running = false;
    ASSERT_TRUE(control.requestFormat(power_test::command()));
    EXPECT_EQ(control.requestFormat(power_test::command()).error(),
              api::FsFormatRefusal::AlreadyRunning);
}

// uses-cert: stamp GOLD 5C77-8F76-7FD0-B5B9
TEST(FsControlTest, NamesARefusalOnALowBattery)
{
    const auto command = platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Http);
    Rig rig;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(storage_test::kGd25q128Answer);
    rig.window.hold = storage::FormatHold::LowPower;
    storage_health::FsControl control{rig.service};
    EXPECT_EQ(control.requestFormat(command).error(),
              api::FsFormatRefusal::BatteryLow);
}

// uses-cert: stamp GOLD 1E44-6EFF-F95B-98B2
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

/// Before the filesystem exists there is nothing to format.
// uses-cert: stamp GOLD DFF2-8381-03F7-649B
TEST(LateFsControlTest, IsUnavailableUntilAttached)
{
    storage_health::LateFsControl late;
    EXPECT_EQ(late.requestFormat(power_test::command()).error(),
              api::FsFormatRefusal::Unavailable);
}

/// A written U3 that does not mount waits for a person; their format
/// through the port the web side holds formats and mounts it (condition 2:
/// only on command).
// uses-cert: stamp GOLD 3230-6DA3-6879-D345
TEST(LateFsControlTest, APersonFormatsARuinedVolumeThroughIt)
{
    Rig rig;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(storage_test::kGd25q128Answer);
    EXPECT_EQ(rig.service.snapshot().diag.reason, FsReason::MountFailed);
    storage_health::FsControl control{rig.service};
    storage_health::LateFsControl late;
    late.attach(control);
    rig.volume.mountResult = {};
    ASSERT_TRUE(late.requestFormat(power_test::command()));
    EXPECT_TRUE(rig.service.step());
    rig.work();
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

}  // namespace
