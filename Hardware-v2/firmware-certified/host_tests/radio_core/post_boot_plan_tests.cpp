// uses-cert: stamp-file GOLD C6EB-B15F-5099-20E4
/// @file
/// Host tests of the exact SET_PROPERTY bytes of each band.

#include <algorithm>

#include <gtest/gtest.h>

#include "post_boot_rig.hpp"
#include "post_boot_test_constants.hpp"

namespace {

/// Applies the band to a ready chip and compares every write.
template <typename Frames>
// uses-cert: stamp GOLD 07A6-D6CB-8367-DBB7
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
// uses-cert: stamp GOLD 6672-4698-4805-7F5E
TEST(PostBootPlan, FmIsTheLegacySequence)
{
    expectFrames(radio::Band::Fm, radio_test::kFmFrames);
}

/// The 23 DAB frames, in the order of the legacy driver.
// uses-cert: stamp GOLD 2297-774C-6C81-1554
TEST(PostBootPlan, DabIsTheLegacySequence)
{
    expectFrames(radio::Band::Dab, radio_test::kDabFrames);
}
