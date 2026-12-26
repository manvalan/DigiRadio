// uses-cert: stamp-file GOLD EB23-5418-8707-09E7
/// @file
/// Host tests of the filesystem service over a blank part: the format it
/// starts by itself, what holds it and what a person may still do.

#include <gtest/gtest.h>

#include "fs_service_rig.hpp"

namespace {

using namespace fs_service_test;

// uses-cert: stamp GOLD B865-6BA2-ADD1-8E24
TEST(FsServiceBlank, TheFirstStepFormatsABlankPartOnceAndMounts)
{
    Rig rig;
    startBlank(rig);
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.turn());
    expectOwnFormat(rig);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
    EXPECT_EQ(rig.io.cleanups, 1);
}

// uses-cert: stamp GOLD D515-B85C-A54E-9DE3
TEST(FsServiceBlank, APartWithContentIsNotFormatted)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    const auto now = rig.service.snapshot();
    EXPECT_EQ(now.state, FsState::Unavailable);
    EXPECT_EQ(now.diag.reason, storage::FsReason::MountFailed);
}

// uses-cert: stamp GOLD 1648-D5BA-2AC6-06B2
TEST(FsServiceBlank, NothingIsAskedOfAnAbsentOrUnknownPart)
{
    for (const auto& answer : {storage_test::kHighAnswer,
                               storage_test::kStrangerAnswer}) {
        Rig rig;
        rig.volume.look.result = storage::FsContent::Blank;
        rig.service.start(U3Probe::read(storage::parseJedecId(answer)));
        EXPECT_FALSE(rig.service.step());
        EXPECT_TRUE(rig.service.step());
        EXPECT_TRUE(rig.volume.calls.empty());
        EXPECT_TRUE(rig.volume.look.seen.empty());
        EXPECT_EQ(rig.service.snapshot().state, FsState::Unavailable);
    }
}

// uses-cert: stamp GOLD DA76-018B-A96D-7325
TEST(FsServiceBlank, AnUpdateThatStartsMeanwhileMakesItWait)
{
    Rig rig;
    startBlank(rig);
    rig.volume.look.during = [&rig] { rig.ota.running = true; };
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.volume.calls.size(), 1U);
    expectBlankWaiting(rig);
    rig.ota.running = false;
    rig.volume.look.during = nullptr;
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    expectLateFormat(rig);
}

/// A format cut half way waits, says so, and is held by an update and by the
/// trial of the image like a blank part, then runs again by itself.
// uses-cert: stamp GOLD E9DC-40C1-A02B-FA58
TEST(FsServiceBlank, AnInterruptedFormatWaitsAndResumesByItself)
{
    Rig rig;
    startBlank(rig);
    rig.volume.look.result = storage::FsContent::PrefixErased;
    rig.ota.running = true;
    rig.window.hold = storage::FormatHold::ImageOnTrial;
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.volume.calls.empty());
    rig.ota.running = false;
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().diag.reason,
              storage::FsReason::FormatInterrupted);
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.volume.calls.empty());
    rig.window.hold = storage::FormatHold::None;
    EXPECT_TRUE(rig.turn());
    expectLateFormat(rig);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

/// While the cut format resumes, the health still names why it runs: a
/// format that was cut, not a mount that failed (Verifica 1, condition 4).
// uses-cert: stamp GOLD 6EA5-A30B-9F3C-600C
TEST(FsServiceBlank, AResumedFormatIsNamedWhileItRuns)
{
    Rig rig;
    startBlank(rig);
    rig.volume.look.result = storage::FsContent::PrefixErased;
    EXPECT_TRUE(rig.service.step());

    const auto running = rig.service.snapshot();
    EXPECT_EQ(running.state, FsState::Formatting);
    EXPECT_EQ(running.diag.reason, storage::FsReason::FormatInterrupted);
}

// uses-cert: stamp GOLD 9BF2-BE90-688B-EE92
TEST(FsServiceBlank, ALowBatteryMakesItWait)
{
    Rig rig;
    expectHeldThenFormatted(rig, storage::FormatHold::LowPower);
}

// uses-cert: stamp GOLD EAD6-AE5B-5A05-7278
TEST(FsServiceBlank, AnImageOnTrialMakesItWait)
{
    Rig rig;
    expectHeldThenFormatted(rig, storage::FormatHold::ImageOnTrial);
}

// uses-cert: stamp GOLD CC9C-BF5D-48BE-5387
TEST(FsServiceBlank, APersonsFormatIsNotHeldAndTakesItsPlace)
{
    Rig rig;
    rig.window.hold = storage::FormatHold::ImageOnTrial;
    startBlank(rig);
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    expectLateFormat(rig);
    rig.window.hold = storage::FormatHold::None;
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

// uses-cert: stamp GOLD 48C4-036C-F65E-07EB
TEST(FsServiceBlank, SaysFormattingAndRefusesFilesMeanwhile)
{
    Rig rig;
    startBlank(rig);
    rig.volume.duringFormat = [&rig] {
        rig.volume.mountResult = {};
        expectBusyFormatting(rig);
    };
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

// uses-cert: stamp GOLD F709-3028-CEC1-4F58
TEST(FsServiceBlank, AFailedFormatIsNotTriedAgainButAPersonMay)
{
    Rig rig;
    startBlank(rig);
    rig.volume.formatResult =
        std::unexpected{platform::PlatformError::Driver};
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Unavailable);
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.service.snapshot().diag.reason,
              storage::FsReason::FormatFailed);
    rig.volume.formatResult = {};
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

}  // namespace
