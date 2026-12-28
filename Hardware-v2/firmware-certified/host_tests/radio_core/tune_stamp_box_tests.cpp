// uses-cert: stamp-file GOLD AEC0-EA0E-74AC-8999
/// @file
/// Q8 of ricezione-v0.14.3.md (R10): the stamp of the last tune that
/// worked, with its capacitor, and its age on the clock of the radio.

#include <gtest/gtest.h>

#include "fake_radio_time.hpp"
#include "health_test_constants.hpp"
#include "radio/tune_stamp_box.hpp"
#include "tune_commands.hpp"

namespace {

/// A box on the fake clock.
// uses-cert: stamp GOLD 2A1A-9CFB-EDA0-154E
struct Rig {
    radio_test::FakeRadioTime time;
    radio::TuneStampBox box{time};

    /// The milliseconds the last tune is old.
    // uses-cert: stamp GOLD C84F-E8CB-2096-8A61
    std::int64_t ageMs() const { return box.lastTune()->since.value(); }
};

// uses-cert: stamp GOLD A2C9-FF67-33AE-286E
TEST(TuneStampBox, holdsNothingBeforeAnyTune)
{
    const Rig rig;

    EXPECT_FALSE(rig.box.lastTune().has_value());
}

/// R10: the capacitor of the tune, and an age that grows with the clock.
// uses-cert: stamp GOLD 68D0-6643-519B-2ABC
TEST(TuneStampBox, stampsATuneWithItsCapacitorAndAges)
{
    Rig rig;
    rig.box.note(radio_test::automaticFmTune(), {});
    ASSERT_TRUE(rig.box.lastTune().has_value());
    EXPECT_EQ(rig.ageMs(), 0);

    rig.time.wait(radio_test::kSampleBootTime);

    EXPECT_EQ(rig.ageMs(), radio_test::kSampleBootTime.value());
    EXPECT_EQ(rig.box.lastTune()->capacitor.chipValue(),
              radio::AntennaCapacitor::automatic().chipValue());
}

/// A new tune starts the age again and brings its own capacitor.
// uses-cert: stamp GOLD 75E6-461B-456C-0EAB
TEST(TuneStampBox, aNewTuneStartsTheAgeAgain)
{
    Rig rig;
    rig.box.note(radio_test::automaticFmTune(), {});
    rig.time.wait(radio_test::kSampleBootTime);

    rig.box.note(radio_test::forcedDabTune(), {});

    ASSERT_TRUE(rig.box.lastTune().has_value());
    EXPECT_EQ(rig.ageMs(), 0);
    EXPECT_EQ(rig.box.lastTune()->capacitor.chipValue(),
              radio_test::kDabForcedAntCap);
}

/// A failed tune, and any command that is not a tune, leave the stamp.
// uses-cert: stamp GOLD 4E02-81E2-D9A0-C7EB
TEST(TuneStampBox, keepsTheStampOfTheLastTuneThatWorked)
{
    Rig rig;
    rig.box.note(radio_test::forcedDabTune(), {});
    rig.time.wait(radio_test::kSampleBootTime);

    rig.box.note(radio_test::automaticFmTune(),
                 std::unexpected(radio::RadioError::CommandRejected));
    rig.box.note(radio::command::Refresh{}, {});

    ASSERT_TRUE(rig.box.lastTune().has_value());
    EXPECT_EQ(rig.ageMs(), radio_test::kSampleBootTime.value());
    EXPECT_EQ(rig.box.lastTune()->capacitor.chipValue(),
              radio_test::kDabForcedAntCap);
}

/// R10: a tune the radio made by itself (a seek that stays, the return
/// after a scan) is stamped when their count grows, with the automatic
/// capacitor of those tunes.
// uses-cert: stamp GOLD 1651-C989-7918-E219
TEST(TuneStampBox, aTuneOfTheRadioIsStampedAutomatic)
{
    Rig rig;
    rig.box.note(radio_test::forcedDabTune(), {});
    rig.time.wait(radio_test::kSampleBootTime);

    rig.box.noteSelfTunes(1);

    ASSERT_TRUE(rig.box.lastTune().has_value());
    EXPECT_EQ(rig.ageMs(), 0);
    EXPECT_EQ(rig.box.lastTune()->capacitor.chipValue(),
              radio::AntennaCapacitor::automatic().chipValue());
}

/// A count of the tunes of the radio already seen stamps nothing.
// uses-cert: stamp GOLD 3AC1-CAFC-FCF7-48C1
TEST(TuneStampBox, aCountAlreadySeenStampsNothing)
{
    Rig rig;
    rig.box.noteSelfTunes(0);
    EXPECT_FALSE(rig.box.lastTune().has_value());
    rig.box.noteSelfTunes(1);
    rig.box.note(radio_test::forcedDabTune(), {});
    rig.time.wait(radio_test::kSampleBootTime);

    rig.box.noteSelfTunes(1);

    EXPECT_EQ(rig.ageMs(), radio_test::kSampleBootTime.value());
    EXPECT_EQ(rig.box.lastTune()->capacitor.chipValue(),
              radio_test::kDabForcedAntCap);
}

/// Neither a command that is not a tune stamps.
// uses-cert: stamp GOLD E835-9C37-6A34-0106
TEST(TuneStampBox, aCommandThatIsNotATuneStampsNothing)
{
    Rig rig;

    rig.box.note(radio::command::Boot{radio::Band::Fm}, {});

    EXPECT_FALSE(rig.box.lastTune().has_value());
}

}  // namespace
