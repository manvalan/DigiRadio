// uses-cert: stamp-file GOLD 01FD-3C91-1352-ADE1
/// @file
/// Host tests of the longest time an installation may take: what the
/// installer does with the slot when it runs out.

#include <optional>

#include <gtest/gtest.h>

#include "installer_fakes.hpp"
#include "recovery/recovery_installer.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;
using recovery::InstallStage;
using recovery::RecoveryInstaller;

/// A radio and one installer on it.
// uses-cert: stamp GOLD 8010-F015-6BE0-1EBC
struct Trial {
    Radio radio;
    recovery::RecoveryEntry entry = entryOf(radio.source.published);
    RecoveryInstaller installer{radio.ports(), entry};

    /// Moves until that stage comes next.
    // uses-cert: stamp GOLD 1804-769B-0BD9-064A
    void reach(InstallStage stage)
    {
        for (std::size_t made = 0; made < kTickLimit; ++made) {
            if (installer.stage() == stage) {
                return;
            }
            ASSERT_TRUE(installer.tick().has_value()) << made;
        }
        ADD_FAILURE() << "never there";
    }

    /// Lets the whole time of an installation pass.
    // uses-cert: stamp GOLD 16A0-5AC2-B3A0-F56E
    void expire()
    {
        radio.clock.at = radio.clock.at + recovery::kInstallDeadline;
    }

    /// The next move, which the deadline refuses.
    // uses-cert: stamp GOLD 8BC6-21B2-E79F-3B7C
    void expectCut()
    {
        const auto moved = installer.tick();
        ASSERT_FALSE(moved.has_value());
        EXPECT_EQ(moved.error(), InstallRefusal::Deadline);
    }

    /// Records that only one try is left for the image.
    // uses-cert: stamp GOLD 08F1-E570-02F3-8662
    void leaveOneTry()
    {
        radio.record.kept = recordOf(entry.fileDigest(), kTwoAttempts,
                                     InstallStage::Verified);
    }
};

// uses-cert: stamp GOLD 8C8E-6FB2-A573-6599
TEST(InstallDeadline, AnInstallationInTimeGoesOn)
{
    Trial trial;
    trial.reach(InstallStage::Writing);
    trial.radio.clock.at =
        trial.radio.clock.at + recovery::kInstallDeadline - kOneMilli;

    EXPECT_TRUE(trial.installer.tick().has_value());
}

// uses-cert: stamp GOLD 16D6-22B3-201D-A255
TEST(InstallDeadline, StopsAWriteAndWaitsToTryAgain)
{
    Trial trial;
    trial.reach(InstallStage::Writing);
    trial.expire();

    trial.expectCut();

    EXPECT_EQ(trial.installer.stage(), InstallStage::Retrying);
    EXPECT_EQ(trial.radio.flash.describe(), boot::SlotContent::Empty);
    EXPECT_EQ(trial.radio.record.kept->stage, InstallStage::Erasing);
    EXPECT_TRUE(trial.radio.source.buffer.empty());
    EXPECT_EQ(trial.installer.tick().error(), InstallRefusal::RetryLater);
}

// uses-cert: stamp GOLD AEB7-4383-769C-DEA1
TEST(InstallDeadline, ErasesTheFirstSectorOfAnImageBeingCheckedAgain)
{
    Trial trial;
    trial.reach(InstallStage::Checking);
    trial.expire();

    trial.expectCut();

    EXPECT_EQ(trial.installer.stage(), InstallStage::Retrying);
    EXPECT_EQ(trial.radio.flash.describe(), boot::SlotContent::Empty);
}

// uses-cert: stamp GOLD DA1D-DAB2-1376-CDC8
TEST(InstallDeadline, LeavesAnUntouchedSlotAsItWas)
{
    Trial trial;
    trial.reach(InstallStage::Verified);
    trial.expire();

    trial.expectCut();

    EXPECT_EQ(trial.installer.stage(), InstallStage::Idle);
    EXPECT_TRUE(trial.radio.flash.log().empty());
    EXPECT_EQ(trial.installer.tick().error(), InstallRefusal::RetryLater);
}

// uses-cert: stamp GOLD 579A-EB0A-0D8D-2ECB
TEST(InstallDeadline, GivesEveryTryItsWholeTime)
{
    Trial trial;
    trial.reach(InstallStage::Writing);
    trial.expire();
    trial.expectCut();
    trial.radio.clock.at = trial.radio.clock.at + kHalfHour;

    trial.reach(InstallStage::Done);

    EXPECT_TRUE(trial.radio.flash.holds(trial.radio.source.published));
}

// uses-cert: stamp GOLD E9C2-F879-5DD8-98DA
TEST(InstallDeadline, LetsAnImageReadBackRightBeRecorded)
{
    Trial trial;
    trial.reach(InstallStage::Recording);
    trial.expire();

    EXPECT_EQ(trial.installer.tick(), InstallStage::Done);
}

// uses-cert: stamp GOLD CE23-9845-8738-7891
TEST(InstallDeadline, PutsTheOldImageBackAfterTheLastTryWithItsOwnTime)
{
    Trial trial;
    trial.leaveOneTry();
    trial.reach(InstallStage::Writing);
    trial.expire();

    EXPECT_EQ(trial.installer.tick(), InstallStage::Restoring);
    for (std::size_t made = 0; made < kTickLimit; ++made) {
        if (!trial.installer.tick()) {
            break;
        }
    }

    EXPECT_EQ(trial.installer.stage(), InstallStage::Failed);
    EXPECT_TRUE(trial.radio.flash.holds(oldRecoveryImage()));
}

/// The tries are over because of the time: the end says so.
// uses-cert: stamp GOLD 13DE-CF55-1AE4-D305
TEST(InstallDeadline, NamesTheDeadlineOnceTheOldImageIsBack)
{
    Trial trial;
    trial.leaveOneTry();
    trial.reach(InstallStage::Writing);
    trial.expire();
    trial.reach(InstallStage::Restoring);

    std::optional<InstallRefusal> ended;
    for (std::size_t made = 0; made < kTickLimit && !ended; ++made) {
        const auto moved = trial.installer.tick();
        ended = moved ? std::nullopt : std::optional{moved.error()};
    }

    EXPECT_EQ(ended, InstallRefusal::Deadline);
    EXPECT_EQ(trial.installer.stage(), InstallStage::Failed);
    EXPECT_EQ(trial.radio.record.kept->stage, InstallStage::Failed);
}

// uses-cert: stamp GOLD 0644-F215-54B6-D5DC
TEST(InstallDeadline, StopsARestoreTooAndGoesOnTrying)
{
    Trial trial;
    trial.leaveOneTry();
    trial.reach(InstallStage::Writing);
    trial.expire();
    trial.reach(InstallStage::Restoring);
    trial.expire();

    trial.expectCut();

    EXPECT_EQ(trial.installer.stage(), InstallStage::Retrying);
    EXPECT_EQ(trial.radio.flash.describe(), boot::SlotContent::Empty);
    EXPECT_EQ(trial.radio.record.kept->stage, InstallStage::Erasing);
}

}  // namespace
