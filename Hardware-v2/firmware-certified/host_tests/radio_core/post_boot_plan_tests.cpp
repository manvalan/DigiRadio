// uses-cert: stamp-file GOLD E52B-24E4-A92B-9517
/// @file
/// Host tests of the exact SET_PROPERTY bytes of each band.

#include <algorithm>
#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "fake_property_register.hpp"
#include "front_end_test_constants.hpp"
#include "post_boot_rig.hpp"
#include "post_boot_test_constants.hpp"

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

/// The value of 0x1712 that the band leaves in the chip.
// uses-cert: stamp GOLD DE43-3040-8E37-F425
std::optional<std::uint16_t> frontEndSwitchOf(radio::Band band)
{
    radio_test::ConfiguratorRig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.apply(band).has_value());
    radio_test::FakePropertyRegister chip;
    for (const auto& each : rig.writes()) {
        chip.note(each);
    }
    return chip.valueOf(radio_test::kFrontEndConfigId);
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
// uses-cert: stamp GOLD 6EE3-AEB7-C3C5-F890
TEST(PostBootPlan, FmOpensTheFrontEndSwitch)
{
    EXPECT_EQ(frontEndSwitchOf(radio::Band::Fm), radio_test::kSwitchOpen);
}

/// R-VHF2: DAB keeps the front end switch closed.
// uses-cert: stamp GOLD D2D6-E83C-135F-B7A3
TEST(PostBootPlan, DabClosesTheFrontEndSwitch)
{
    EXPECT_EQ(frontEndSwitchOf(radio::Band::Dab),
              radio_test::kSwitchClosed);
}
