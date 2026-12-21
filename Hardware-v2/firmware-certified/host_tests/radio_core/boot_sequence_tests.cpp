// uses-cert: stamp-file GOLD CCF3-0A0C-A910-9BFC
/// @file
/// Host tests of the order of the boot: reset, commands, waits.

#include <algorithm>

#include <gtest/gtest.h>

#include "boot_rig.hpp"

namespace {

using radio_test::Step;

/// The journal with the SET_PROPERTY commands of FM at its end.
// uses-cert: stamp GOLD A996-DCEB-4722-6456
radio_test::Journal configured(radio_test::Journal journal)
{
    journal.insert(journal.end(), radio_test::kFmProperties,
                   {Step::Command, radio_test::kSeenSetProperty});
    return journal;
}

/// The legacy sequence before the configuration, line by line.
const radio_test::Journal kBootJournal = {
    {Step::Rstb, 0},
    {Step::Wait, radio_test::kSeenResetLowMs},
    {Step::Rstb, 1},
    {Step::Wait, radio_test::kSeenResetSettleMs},
    {Step::Command, radio_test::kSeenPowerUp},
    {Step::Wait, radio_test::kSeenPowerUpSettleMs},
    {Step::Command, radio_test::kSeenPartInfo},
    {Step::Command, radio_test::kSeenLoadInit},
    {Step::Command, radio_test::kSeenHostLoad},
    {Step::Wait, radio_test::kSeenPatchSettleMs},
    {Step::Command, radio_test::kSeenLoadInit},
    {Step::Command, radio_test::kSeenHostLoad},
    {Step::Command, radio_test::kSeenBoot},
    {Step::Command, radio_test::kSeenSysState},
};

}  // namespace

/// RSTB, waits and commands come in the legacy order.
// uses-cert: stamp GOLD EDE3-3927-5015-9883
TEST(BootSequence, FollowsTheLegacyOrder)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_EQ(rig.bench.journal, configured(kBootJournal));
    EXPECT_TRUE(rig.loader.state().isBooted(radio::Band::Fm));
}

/// POWER_UP carries the crystal data that was passed in.
// uses-cert: stamp GOLD 18FD-AACB-A8FD-C5FC
TEST(BootSequence, PowersUpWithTheBoardCrystal)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_TRUE(std::ranges::equal(rig.bench.chip.powerUpSent(),
                                   radio_test::kBootPowerUpBytes));
}

/// Patch first, then the application of the band.
// uses-cert: stamp GOLD 4847-7D2E-0DCD-069C
TEST(BootSequence, LoadsTheApplicationOfTheBand)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().image = radio_test::kRunsDab;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Dab).has_value());
    const std::vector<std::size_t> expected = {
        radio_test::kPatchSize + radio_test::kLoadHeader,
        radio_test::kDabSize + radio_test::kLoadHeader};
    EXPECT_EQ(rig.bench.chip.loads(), expected);
    EXPECT_TRUE(rig.loader.state().isBooted(radio::Band::Dab));
}

/// The chip of a slow boot becomes ready within the CTS limit.
// uses-cert: stamp GOLD CF3F-EAB1-65EC-EF50
TEST(BootSequence, WaitsForASlowBoot)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().bootMs = radio_test::kSlowBootMs;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_GE(rig.loader.report().durationMs, radio_test::kSlowBootMs);
}

/// Part information is read and kept.
// uses-cert: stamp GOLD 024E-17F7-4740-D5E4
TEST(BootSequence, KeepsThePartInfo)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    const auto& info = rig.loader.report().partInfo;
    ASSERT_TRUE(info.has_value());
    EXPECT_EQ(info->chipRevision, radio_test::kChipRevision);
    EXPECT_EQ(info->romId, radio_test::kRomId);
    EXPECT_EQ(info->part, radio_test::kPartNumber);
}

/// The duration is the time the clock moved.
// uses-cert: stamp GOLD 06F8-EC7D-A468-AC4F
TEST(BootSequence, ReportsTheDuration)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_EQ(rig.loader.report().durationMs, rig.bench.time.nowMs());
}
