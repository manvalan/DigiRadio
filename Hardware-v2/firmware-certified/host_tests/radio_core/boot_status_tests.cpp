// uses-cert: stamp-file GOLD 7BF5-D213-4850-35FA
/// @file
/// Host tests of the boot query and of the gate of the tuners.

#include <gtest/gtest.h>

#include "boot_rig.hpp"
#include "fake_boot_status.hpp"
#include "radio/boot_status.hpp"

/// A chip that has not booted a band cannot be used.
// uses-cert: stamp GOLD 608B-B668-D958-15C0
TEST(BootStatus, OffAndFailedAreNotBooted)
{
    const radio_test::FakeBootStatus off{radio::BootState{}};
    const radio_test::FakeBootStatus failed{
        radio::BootState::failed(radio::RadioError::ChipMute)};
    for (const radio::IBootStatus* status : {&off, &failed}) {
        const auto gate = radio::requireBooted(*status, radio::Band::Fm);
        ASSERT_FALSE(gate.has_value());
        EXPECT_EQ(gate.error(), radio::RadioError::NotBooted);
    }
}

/// The other band is loaded.
// uses-cert: stamp GOLD 0DB5-1D35-9471-F105
TEST(BootStatus, OtherBandIsWrongBand)
{
    const radio_test::FakeBootStatus dab{
        radio::BootState::booted(radio::Band::Dab)};
    const auto gate = radio::requireBooted(dab, radio::Band::Fm);
    ASSERT_FALSE(gate.has_value());
    EXPECT_EQ(gate.error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(radio::requireBooted(dab, radio::Band::Dab).has_value());
}

/// The boot loader answers the query.
// uses-cert: stamp GOLD B52E-8FB9-F5CB-0D2C
TEST(BootStatus, TheLoaderIsABootStatus)
{
    radio_test::LoaderRig rig;
    const radio::IBootStatus& status = rig.loader;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_TRUE(radio::requireBooted(status, radio::Band::Fm).has_value());
}
