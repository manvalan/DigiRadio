// uses-cert: stamp-file GOLD 06E1-49C4-05A6-EBB6
/// @file
/// Host tests of the order of the boot: reset, commands, waits.

#include <algorithm>

#include <gtest/gtest.h>

#include "boot_rig.hpp"
#include "xtal_record_values.hpp"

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

/// The payload of a transfer starts with the byte at this place of the
/// image and goes on with zeros only.
// uses-cert: stamp GOLD 4B50-F8EF-4792-928E
void expectPadded(const std::vector<std::uint8_t>& transfer,
                  std::size_t lastAt)
{
    const auto payload =
        std::span(transfer).subspan(radio_test::kLoadHeader);
    EXPECT_EQ(payload.front(), static_cast<std::uint8_t>(
                                   lastAt * radio_test::kByteStep));
    EXPECT_TRUE(std::ranges::all_of(payload.subspan(1), [](auto byte) {
        return byte == 0;
    }));
}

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

/// A value that changes reaches the chip at the next boot.
// uses-cert: stamp GOLD 4657-D949-1915-CCC0
TEST(BootSequence, AsksTheSourceAtEveryBoot)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().image = radio_test::kRunsDab;
    rig.source.params = radio_test::kRecordParams;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Dab).has_value());
    EXPECT_TRUE(std::ranges::equal(rig.bench.chip.powerUpSent(),
                                   radio_test::kRecalibratedBytes));
}

/// Patch first, then the application of the band.
// uses-cert: stamp GOLD 2C62-02AC-A737-F054
TEST(BootSequence, LoadsTheApplicationOfTheBand)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().image = radio_test::kRunsDab;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Dab).has_value());
    const std::vector<std::size_t> expected = {
        radio_test::kPatchTransfer,
        radio_test::kChunk + radio_test::kLoadHeader};
    EXPECT_EQ(radio_test::sizesOf(rig.bench.chip.loads()), expected);
    EXPECT_TRUE(rig.loader.state().isBooted(radio::Band::Dab));
}

/// The chip of a slow boot becomes ready within the CTS limit.
// uses-cert: stamp GOLD 60E5-2B5C-6B9E-5FFC
TEST(BootSequence, WaitsForASlowBoot)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().bootMs = radio_test::kSlowBootMs;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_GE(rig.loader.report().duration.value(),
              radio_test::kSlowBootMs);
}

/// Part information is read and kept.
// uses-cert: stamp GOLD 2FEE-99C1-BFE2-902C
TEST(BootSequence, KeepsThePartInfo)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    const auto& info = rig.loader.report().partInfo;
    ASSERT_TRUE(info.has_value());
    EXPECT_EQ(info->chipRevision.value(), radio_test::kChipRevision);
    EXPECT_EQ(info->romId.value(), radio_test::kRomId);
    EXPECT_EQ(info->part.value(), radio_test::kPartNumber);
}

/// The duration is the time the clock moved.
// uses-cert: stamp GOLD AB41-108F-C9CA-9F7A
TEST(BootSequence, ReportsTheDuration)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_EQ(rig.loader.report().duration,
              rig.bench.time.now().fromOrigin());
}

/// The ROM patch goes in pieces of 124 bytes, as the legacy firmware sends
/// it: the last one is padded with zeros to the full length.
// uses-cert: stamp GOLD 38F8-2252-9CED-20C1
TEST(BootSequence, LoadsThePatchInPiecesOfTheLegacy)
{
    radio_test::LoaderRig rig;
    rig.images.patch = radio_test::FakeImage(radio_test::kOddPatchSize);
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    const std::vector<std::size_t> expected = {
        radio_test::kPatchTransfer, radio_test::kPatchTransfer,
        radio_test::kPatchTransfer,
        radio_test::kChunk + radio_test::kLoadHeader};
    const auto& loads = rig.bench.chip.loads();
    ASSERT_EQ(radio_test::sizesOf(loads), expected);
    expectPadded(loads[2], radio_test::kOddPatchSize - 1);
}

/// The application goes in pieces of 2044 bytes, the last one padded too.
// uses-cert: stamp GOLD A0A8-6199-5430-40FB
TEST(BootSequence, LoadsTheApplicationInFullPieces)
{
    radio_test::LoaderRig rig;
    rig.images.fm = radio_test::FakeImage(radio_test::kOddImageSize);
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    const std::vector<std::size_t> expected = {
        radio_test::kPatchTransfer,
        radio_test::kChunk + radio_test::kLoadHeader,
        radio_test::kChunk + radio_test::kLoadHeader};
    const auto& loads = rig.bench.chip.loads();
    ASSERT_EQ(radio_test::sizesOf(loads), expected);
    expectPadded(loads.back(), radio_test::kChunk);
}
