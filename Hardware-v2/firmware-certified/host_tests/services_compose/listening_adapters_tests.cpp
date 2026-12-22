// uses-cert: stamp-file GOLD 7BFE-C42A-4B25-EBD8
/// @file
/// Tests of the adapters between the ports of the services.
#include <gtest/gtest.h>

#include <vector>

#include "compose/standby_ledger.hpp"
#include "services_compose/compose_test_constants.hpp"
#include "services_compose/listening_rig.hpp"

namespace {

using compose_test::kChosenVolumeDb;
using svc::AudioSource;
using svc::SourceResumeError;

/// The adapters over the wired rig.
// uses-cert: stamp GOLD FA59-BE7D-A8A0-D97A
class AdaptersFixture : public ::testing::Test {
protected:
    compose_test::ListeningRig rig_;
    compose::StandbyLedger ledger_{rig_.selector, rig_.cycle};
};

}  // namespace

/// The selector reads the volume the listener chose.
// uses-cert: stamp GOLD EEB1-6691-F1B9-15EE
TEST_F(AdaptersFixture, ChosenVolumeIsTheRememberedOne)
{
    ASSERT_TRUE(rig_.memory.chooseVolume(kChosenVolumeDb, 0));

    EXPECT_EQ(rig_.chosen.volumeDb(), kChosenVolumeDb);
}

/// The restore and the selector see the same supply.
// uses-cert: stamp GOLD 1C40-70B4-F7FE-8E36
TEST_F(AdaptersFixture, CycleViewFollowsTheStatus)
{
    EXPECT_FALSE(rig_.cycle.analogOn());
    rig_.board.analog_.on = true;

    EXPECT_TRUE(rig_.cycle.analogOn());
    EXPECT_EQ(rig_.cycle.powerCycles(), rig_.board.analog_.cycles);
}

/// A source with no hardware role stays Unavailable, so another is taken.
// uses-cert: stamp GOLD EEC3-6163-F788-108E
TEST_F(AdaptersFixture, UnavailableSourceIsKeptUnavailable)
{
    const auto selected = rig_.source.select(AudioSource::Bluetooth);

    ASSERT_FALSE(selected);
    EXPECT_EQ(selected.error(), SourceResumeError::Unavailable);
}

/// Every other refusal may be tried again.
// uses-cert: stamp GOLD 0572-1545-4386-D4D3
TEST_F(AdaptersFixture, OtherRefusalsAreFailures)
{
    const auto selected = rig_.source.select(AudioSource::Dab);

    ASSERT_FALSE(selected);
    EXPECT_EQ(selected.error(), SourceResumeError::Failed);
}

/// Sync writes again what a power-on lost, when the memory agrees.
// uses-cert: stamp GOLD 2AD8-57B9-9452-130C
TEST_F(AdaptersFixture, SyncRoutesTheRememberedSource)
{
    rig_.board.analog_.on = true;

    EXPECT_TRUE(rig_.source.sync());
    EXPECT_EQ(rig_.board.route_.routed,
              std::vector<AudioSource>{AudioSource::Fm});
}

/// It never routes a source the listener did not leave: select follows.
// uses-cert: stamp GOLD BFD5-ADDE-98A0-020C
TEST_F(AdaptersFixture, SyncLeavesAnotherSourceToSelect)
{
    rig_.board.analog_.on = true;
    ASSERT_TRUE(rig_.memory.chooseSource(AudioSource::Dab, 0));

    EXPECT_TRUE(rig_.source.sync());
    EXPECT_TRUE(rig_.board.route_.routed.empty());
    EXPECT_EQ(rig_.source.lastRadio(), AudioSource::Fm);
}

/// The ledger remembers a standby until leave.
// uses-cert: stamp GOLD 8693-BAA7-D78A-CA99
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
// uses-cert: stamp GOLD 2404-BB03-40A6-796C
TEST_F(AdaptersFixture, LedgerIgnoresARefusedStandby)
{
    EXPECT_FALSE(ledger_.enter());

    EXPECT_FALSE(ledger_.held());
}

/// A new power-on of the DSP has undone the standby.
// uses-cert: stamp GOLD A998-645B-371A-628D
TEST_F(AdaptersFixture, LedgerForgetsAtANewPowerCycle)
{
    rig_.board.analog_.on = true;
    ASSERT_TRUE(ledger_.enter());

    rig_.board.analog_.cycles = rig_.board.analog_.cycles.next();

    EXPECT_FALSE(ledger_.held());
}
