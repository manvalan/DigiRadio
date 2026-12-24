// uses-cert: stamp-file GOLD 251A-69C4-169F-4444
/// @file
/// Tests of the adapters between the ports of the services.
#include <gtest/gtest.h>

#include <vector>

#include "compose/standby_ledger.hpp"
#include "instant_at.hpp"
#include "services_compose/compose_test_constants.hpp"
#include "services_compose/listening_rig.hpp"

namespace {

using compose_test::kAtBoot;
using compose_test::kChosenVolume;
using svc::AudioSource;
using svc::SourceResumeError;
using test_time::at;

/// The adapters over the wired rig.
// uses-cert: stamp GOLD 2DC0-D93A-D4B4-10D5
class AdaptersFixture : public ::testing::Test {
protected:
    compose_test::ListeningRig rig_;
    compose::StandbyLedger ledger_{rig_.selector, rig_.cycle};
};

}  // namespace

/// The selector reads the volume the listener chose.
// uses-cert: stamp GOLD 3F01-7E37-020A-F294
TEST_F(AdaptersFixture, ChosenVolumeIsTheRememberedOne)
{
    ASSERT_TRUE(rig_.memory.chooseVolume(kChosenVolume, at(kAtBoot)));

    EXPECT_EQ(rig_.chosen.volume(), kChosenVolume);
}

/// The restore and the selector see the same supply.
// uses-cert: stamp GOLD ABBE-74E6-3550-B292
TEST_F(AdaptersFixture, CycleViewFollowsTheStatus)
{
    EXPECT_FALSE(rig_.cycle.analogOn());
    rig_.board.analog_.on = true;

    EXPECT_TRUE(rig_.cycle.analogOn());
    EXPECT_TRUE(rig_.cycle.powerEpoch() == rig_.board.analog_.epoch);
}

/// A source with no hardware role stays Unavailable, so another is taken.
// uses-cert: stamp GOLD E814-03CF-E54D-A78E
TEST_F(AdaptersFixture, UnavailableSourceIsKeptUnavailable)
{
    const auto selected = rig_.source.select(AudioSource::Bluetooth);

    ASSERT_FALSE(selected);
    EXPECT_EQ(selected.error(), SourceResumeError::Unavailable);
}

/// Every other refusal may be tried again.
// uses-cert: stamp GOLD F73A-8422-2D1C-EDB0
TEST_F(AdaptersFixture, OtherRefusalsAreFailures)
{
    const auto selected = rig_.source.select(AudioSource::Dab);

    ASSERT_FALSE(selected);
    EXPECT_EQ(selected.error(), SourceResumeError::Failed);
}

/// Sync writes again what a power-on lost, when the memory agrees.
// uses-cert: stamp GOLD 7AF8-53FC-9388-9704
TEST_F(AdaptersFixture, SyncRoutesTheRememberedSource)
{
    rig_.board.analog_.on = true;

    EXPECT_TRUE(rig_.source.sync());
    EXPECT_EQ(rig_.board.route_.routed,
              std::vector<AudioSource>{AudioSource::Fm});
}

/// It never routes a source the listener did not leave: select follows.
// uses-cert: stamp GOLD 4BDC-4511-9BE9-F7C5
TEST_F(AdaptersFixture, SyncLeavesAnotherSourceToSelect)
{
    rig_.board.analog_.on = true;
    ASSERT_TRUE(rig_.memory.chooseSource(AudioSource::Dab, at(kAtBoot)));

    EXPECT_TRUE(rig_.source.sync());
    EXPECT_TRUE(rig_.board.route_.routed.empty());
    EXPECT_EQ(rig_.source.lastRadio(), AudioSource::Fm);
}

/// The ledger remembers a standby until leave.
// uses-cert: stamp GOLD 0EB0-A484-E714-FD72
TEST_F(AdaptersFixture, LedgerFollowsEnterAndLeave)
{
    rig_.board.analog_.on = true;
    EXPECT_FALSE(ledger_.held());

    ASSERT_TRUE(ledger_.enter());
    EXPECT_TRUE(ledger_.held());
    ASSERT_TRUE(ledger_.leave());
    EXPECT_FALSE(ledger_.held());
}

/// A refused standby is not held.
// uses-cert: stamp GOLD F9B3-657C-B047-3A9A
TEST_F(AdaptersFixture, LedgerIgnoresARefusedStandby)
{
    EXPECT_FALSE(ledger_.enter());

    EXPECT_FALSE(ledger_.held());
}

/// A new power-on of the DSP has undone the standby.
// uses-cert: stamp GOLD ABA0-5B95-F319-3B35
TEST_F(AdaptersFixture, LedgerForgetsAtANewPowerCycle)
{
    rig_.board.analog_.on = true;
    ASSERT_TRUE(ledger_.enter());

    rig_.board.analog_.epoch = rig_.board.analog_.epoch.next();

    EXPECT_FALSE(ledger_.held());
}
