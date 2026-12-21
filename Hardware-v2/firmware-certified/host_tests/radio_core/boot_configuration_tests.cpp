// uses-cert: stamp-file GOLD C2BE-1C76-0768-4669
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
// uses-cert: stamp GOLD 7498-D14B-8E1D-849A
std::size_t propertiesSent(const LoaderRig& rig)
{
    const radio_test::Event sent{Step::Command,
                                 radio_test::kSeenSetProperty};
    return static_cast<std::size_t>(
        std::ranges::count(rig.bench.journal, sent));
}

/// Boots FM and checks that it fails without a single property.
// uses-cert: stamp GOLD EE72-21E8-C9EE-B143
void expectNoProperty(LoaderRig& rig)
{
    EXPECT_FALSE(rig.loader.boot(Band::Fm).has_value());
    EXPECT_EQ(propertiesSent(rig), 0);
    EXPECT_FALSE(rig.loader.report().rejectedProperty.has_value());
}

}  // namespace

/// A refused property fails the boot, holds RSTB low and is reported.
// uses-cert: stamp GOLD 9D99-0EFE-D4AC-6F86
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
// uses-cert: stamp GOLD D534-4098-E101-9F65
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
// uses-cert: stamp GOLD D485-87CF-E33C-4236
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
// uses-cert: stamp GOLD 17B3-CB49-7D5E-F1C1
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
// uses-cert: stamp GOLD BBFA-9341-5F99-372D
TEST(BootLoader, SameBandDoesNotResend)
{
    LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(Band::Fm).has_value());
    ASSERT_TRUE(rig.loader.boot(Band::Fm).has_value());
    EXPECT_EQ(propertiesSent(rig), radio_test::kFmProperties);
}

/// Each change of band sends the list of the new one.
// uses-cert: stamp GOLD 658F-2C53-1F36-413E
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
// uses-cert: stamp GOLD 5245-A24C-AE89-3476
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
