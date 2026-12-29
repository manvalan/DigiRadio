// uses-cert: stamp-file GOLD 2759-1859-866C-054F
/// @file
/// Host tests of the exact SET_PROPERTY bytes of each band.

#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>

#include <gtest/gtest.h>

#include "fake_property_register.hpp"
#include "front_end_test_constants.hpp"
#include "post_boot_rig.hpp"
#include "post_boot_test_constants.hpp"
#include "radio/post_boot_plan.hpp"

namespace {

/// Applies the band to a ready chip and compares every write.
template <typename Frames>
// uses-cert: stamp GOLD E143-F6D0-3BA4-8BDD
void expectFrames(radio::Band band, const Frames& frames)
{
    radio_test::ConfiguratorRig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    ASSERT_TRUE(rig.apply(band).has_value());
    const auto writes = rig.writes();
    ASSERT_EQ(writes.size(), frames.size());
    for (std::size_t i = 0; i < frames.size(); ++i) {
        EXPECT_TRUE(std::ranges::equal(writes[i], frames[i])) << "row " << i;
    }
}

/// The value of a property that the band leaves in the chip.
// uses-cert: stamp GOLD C124-D32A-5DD5-6F29
std::optional<std::uint16_t> propertyAfter(radio::Band band,
                                           std::uint16_t id)
{
    radio_test::ConfiguratorRig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.apply(band).has_value());
    radio_test::FakePropertyRegister chip;
    for (const auto& each : rig.writes()) {
        chip.note(each);
    }
    return chip.valueOf(id);
}

/// True when the plan of the band sets no FM soft mute, high cut or
/// blend property.
// uses-cert: stamp GOLD A34C-967A-FC20-A611
bool leavesTheFmAcfGroup(radio::Band band)
{
    return std::ranges::none_of(
        radio::PostBootPlan::forBand(band), [](const radio::Property& each) {
            const auto id = std::to_underlying(each.id());
            return id >= radio_test::kFmAcfFirstId &&
                   id <= radio_test::kFmAcfLastId;
        });
}

}  // namespace

/// The 20 FM frames, in the order of the legacy driver, 0x1712 aside.
// uses-cert: stamp GOLD 5957-78A1-B8C8-5D01
TEST(PostBootPlan, FmIsTheLegacySequence)
{
    expectFrames(radio::Band::Fm, radio_test::kFmFrames);
}

/// The 23 DAB frames, in the order of the legacy driver.
// uses-cert: stamp GOLD BBCA-3BAE-297F-7765
TEST(PostBootPlan, DabIsTheLegacySequence)
{
    expectFrames(radio::Band::Dab, radio_test::kDabFrames);
}

/// R-VHF1: FM opens the front end switch, as the datasheet default.
// uses-cert: stamp GOLD A2D7-4EEB-F17C-8E06
TEST(PostBootPlan, FmOpensTheFrontEndSwitch)
{
    EXPECT_EQ(propertyAfter(radio::Band::Fm, radio_test::kFrontEndConfigId),
              radio_test::kSwitchOpen);
}

/// R-VHF2: DAB keeps the front end switch closed.
// uses-cert: stamp GOLD DBCC-8487-291F-1D2A
TEST(PostBootPlan, DabClosesTheFrontEndSwitch)
{
    EXPECT_EQ(propertyAfter(radio::Band::Dab, radio_test::kFrontEndConfigId),
              radio_test::kSwitchClosed);
}

/// R2: the thresholds of a valid FM station that the seek obeys.
// uses-cert: stamp GOLD B463-18E4-F950-0A7D
TEST(PostBootPlan, FmSetsTheThresholdsOfTheSeek)
{
    EXPECT_EQ(propertyAfter(radio::Band::Fm, radio_test::kValidRssiId),
              radio_test::kSeekRssiDbuv);
    EXPECT_EQ(propertyAfter(radio::Band::Fm, radio_test::kValidSnrId),
              radio_test::kSeekSnrDb);
}

/// R4: the shortest periods between two service lists.
// uses-cert: stamp GOLD 3FF1-F7EC-3CB3-BA77
TEST(PostBootPlan, DabSetsThePeriodsOfTheServiceList)
{
    EXPECT_EQ(propertyAfter(radio::Band::Dab, radio_test::kListPeriodId),
              radio_test::kListPeriod);
    EXPECT_EQ(propertyAfter(radio::Band::Dab, radio_test::kReconfigPeriodId),
              radio_test::kListPeriod);
}

/// Characterization before the curve (Q11): DAB gets the AN851 row.
// uses-cert: stamp GOLD 6A76-03DD-4F96-BDDE
TEST(PostBootPlan, DabGetsTheVaractorRowOfToday)
{
    EXPECT_EQ(propertyAfter(radio::Band::Dab, radio_test::kFrontEndSlopeId),
              radio_test::kDabSlopeToday);
    EXPECT_EQ(
        propertyAfter(radio::Band::Dab, radio_test::kFrontEndInterceptId),
        radio_test::kDabInterceptToday);
}

/// Characterization before the curve (Q11): FM gets the AN851 row.
// uses-cert: stamp GOLD BF6B-903E-4D37-FBF5
TEST(PostBootPlan, FmGetsTheVaractorRowOfToday)
{
    EXPECT_EQ(propertyAfter(radio::Band::Fm, radio_test::kFrontEndSlopeId),
              radio_test::kFmSlopeToday);
    EXPECT_EQ(
        propertyAfter(radio::Band::Fm, radio_test::kFrontEndInterceptId),
        radio_test::kFmInterceptToday);
}

/// Characterization before the ACF group (F0): neither band writes a
/// property between 0x3500 and 0x37FF, so blend, high cut and soft mute
/// stay at the chip defaults.
// uses-cert: stamp GOLD C17E-A69D-F10B-4EE7
TEST(PostBootPlan, NoBandWritesTheFmAcfGroupToday)
{
    EXPECT_TRUE(leavesTheFmAcfGroup(radio::Band::Fm));
    EXPECT_TRUE(leavesTheFmAcfGroup(radio::Band::Dab));
}
