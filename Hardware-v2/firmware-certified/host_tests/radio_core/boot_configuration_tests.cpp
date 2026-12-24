// uses-cert: stamp-file GOLD 2431-5B50-93C2-C731
/// @file
/// Host tests of the configuration as the last step of the boot.

#include <algorithm>

#include <gtest/gtest.h>

#include "boot_rig.hpp"

namespace {

using radio::Band;
using radio_test::LoaderRig;
using radio_test::Step;

/// SET_PROPERTY commands the chip has received.
// uses-cert: stamp GOLD BA46-06D2-AED4-E99E
std::size_t propertiesSent(const LoaderRig& rig)
{
    const radio_test::Event sent{Step::Command,
                                 radio_test::kSeenSetProperty};
    return static_cast<std::size_t>(
        std::ranges::count(rig.bench.journal, sent));
}

/// Boots FM and checks that it fails without a single property.
// uses-cert: stamp GOLD 448A-4488-D04E-B17D
void expectNoProperty(LoaderRig& rig)
{
    EXPECT_FALSE(rig.loader.boot(Band::Fm).has_value());
    EXPECT_EQ(propertiesSent(rig), 0);
    EXPECT_FALSE(rig.loader.report().rejectedProperty.has_value());
}

}  // namespace

/// A refused property fails the boot, holds RSTB low and is reported.
// uses-cert: stamp GOLD 573B-8D5D-3C7D-6E76
TEST(BootLoader, ConfigurationFailureHoldsTheChipInReset)
{
    LoaderRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenSetProperty;
    const auto outcome = rig.loader.boot(Band::Fm);
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(outcome.error(), radio::RadioError::CommandRejected);
    EXPECT_EQ(rig.loader.state().phase(), radio::BootPhase::Failed);
    EXPECT_EQ(rig.bench.journal.back(), (radio_test::Event{Step::Rstb, 0}));
    EXPECT_EQ(rig.loader.report().rejectedProperty,
              radio::PropertyId::InterruptEnable);
}

/// The bootloader, or the other application, gets no property.
// uses-cert: stamp GOLD 72F3-6EF6-112D-FAE2
TEST(BootLoader, NoPropertyWhenTheWrongImageRuns)
{
    for (const auto image :
         {radio_test::kRunsBootloader, radio_test::kRunsDab}) {
        LoaderRig rig;
        rig.bench.chip.script().image = image;
        expectNoProperty(rig);
    }
}

/// A corrupt or unreadable image gets no property.
// uses-cert: stamp GOLD FC41-769A-937E-0BB5
TEST(BootLoader, NoPropertyWhenAnImageIsBad)
{
    LoaderRig corrupt;
    corrupt.images.fm.corrupt();
    expectNoProperty(corrupt);
    LoaderRig missing;
    missing.images.patch.breakReads();
    expectNoProperty(missing);
}

/// A mute chip, or a refused host load, gets no property.
// uses-cert: stamp GOLD 6449-9A43-092E-A8BE
TEST(BootLoader, NoPropertyWhenTheLoadFails)
{
    LoaderRig mute;
    mute.bench.chip.script().mute = true;
    expectNoProperty(mute);
    LoaderRig refused;
    refused.bench.chip.script().refused = radio_test::kSeenHostLoad;
    expectNoProperty(refused);
}

/// A band that already runs is not configured again.
// uses-cert: stamp GOLD 0C71-E005-4BFE-60A3
TEST(BootLoader, SameBandDoesNotResend)
{
    LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(Band::Fm).has_value());
    ASSERT_TRUE(rig.loader.boot(Band::Fm).has_value());
    EXPECT_EQ(propertiesSent(rig), radio_test::kFmProperties);
}

/// Each change of band sends the list of the new one.
// uses-cert: stamp GOLD 5ABA-B12F-AD2D-DA2C
TEST(BootLoader, BandChangeSendsTheOtherSet)
{
    LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(Band::Fm).has_value());
    rig.bench.chip.script().image = radio_test::kRunsDab;
    ASSERT_TRUE(rig.loader.boot(Band::Dab).has_value());
    EXPECT_EQ(propertiesSent(rig),
              radio_test::kFmProperties + radio_test::kDabProperties);
}

/// A retry after a failed configuration sends the whole list.
// uses-cert: stamp GOLD B11E-F3AA-62CA-6A3B
TEST(BootLoader, FailedBootThenRetrySendsAll)
{
    LoaderRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenSetProperty;
    ASSERT_FALSE(rig.loader.boot(Band::Fm).has_value());
    rig.bench.chip.script().refused.reset();
    ASSERT_TRUE(rig.loader.boot(Band::Fm).has_value());
    EXPECT_EQ(propertiesSent(rig), radio_test::kFmProperties + 1);
    EXPECT_FALSE(rig.loader.report().rejectedProperty.has_value());
}
