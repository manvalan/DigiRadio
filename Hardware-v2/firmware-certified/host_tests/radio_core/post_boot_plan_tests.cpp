// uses-cert: stamp-file GOLD 7091-4428-F783-7300
/// @file
/// Host tests of the exact SET_PROPERTY bytes of each band.

#include <algorithm>

#include <gtest/gtest.h>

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

}  // namespace

/// The 20 FM frames, in the order of the legacy driver.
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
