// uses-cert: stamp-file GOLD 2FA0-9D2E-B133-DC36
/// @file
/// Host tests of the writes of the trial image sent after the plan: only
/// those of the band that boots, and the first one the chip refuses stops
/// them and is reported.

#include <gtest/gtest.h>

#include "post_boot_rig.hpp"
#include "post_boot_test_constants.hpp"
#include "radio/trial_overrides.hpp"
#include "trial_test_constants.hpp"

namespace {

/// A write kept for the band at this free address.
// uses-cert: stamp GOLD 0CD9-17F0-3223-F5F0
void keep(radio::TrialOverrides& overrides, radio::Band band,
          std::uint16_t address)
{
    overrides.adopt(band,
                    radio::PropertyAddress::writable(address).value(),
                    radio::PropertyWord(trial_test::kWord));
}

/// The id of the property the trial writes at this address.
// uses-cert: stamp GOLD 88B9-92B2-362E-0497
radio::PropertyId idOf(std::uint16_t address)
{
    return radio::RawProperties::of(
               radio::PropertyAddress::readable(address),
               radio::PropertyWord(trial_test::kWord))
        .id();
}

}  // namespace

/// A DAB boot sends the DAB plan and no write kept for FM.
// uses-cert: stamp GOLD 0594-3A54-F405-94AA
TEST(PostBootWrites, DabBootSkipsTheFmWrites)
{
    radio_test::ConfiguratorRig rig;
    radio::TrialOverrides overrides;
    keep(overrides, radio::Band::Fm, trial_test::kFreeAddress);
    rig.setup.addAfterPlan(&overrides);
    rig.spi.addReply(radio_test::kReadyReply);
    ASSERT_TRUE(rig.apply(radio::Band::Dab).has_value());
    EXPECT_EQ(rig.writes().size(), radio_test::kDabFrames.size());
}

/// The first kept write the chip refuses stops the rest and is reported.
// uses-cert: stamp GOLD 1E11-AC41-076B-2719
TEST(PostBootWrites, RefusedWriteStopsAndIsReported)
{
    radio_test::ConfiguratorRig rig;
    radio::TrialOverrides overrides;
    keep(overrides, radio::Band::Fm, trial_test::kFreeAddress);
    keep(overrides, radio::Band::Fm, trial_test::kOtherAddress);
    rig.setup.addAfterPlan(&overrides);
    rig.spi.addReply(radio_test::kReadyReply, radio_test::kFmFrames.size());
    rig.spi.addReply(radio_test::kRejectedReply);
    const radio::RadioStatus outcome = rig.apply(radio::Band::Fm);
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(outcome.error(), radio::RadioError::CommandRejected);
    EXPECT_EQ(rig.writes().size(), radio_test::kFmFrames.size() + 1);
    EXPECT_EQ(rig.setup.failedProperty(), idOf(trial_test::kFreeAddress));
}
