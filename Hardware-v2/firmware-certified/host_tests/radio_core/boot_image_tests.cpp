// uses-cert: stamp-file GOLD CE45-5B45-0C19-4A82
/// @file
/// Host tests of the image check that precedes a boot.

#include <gtest/gtest.h>

#include "boot_rig.hpp"

namespace {

/// Expects the boot to fail this way without touching the chip.
// uses-cert: stamp GOLD 5F8C-94D5-D53E-1346
void expectUntouched(radio_test::LoaderRig& rig, radio::RadioError error)
{
    const auto result = rig.loader.boot(radio::Band::Fm);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error);
    EXPECT_EQ(rig.loader.state().error(), error);
    EXPECT_TRUE(rig.bench.journal.empty());
}

}  // namespace

/// An empty application image is missing.
// uses-cert: stamp GOLD 9173-0C85-550A-6D11
TEST(BootImages, MissingApplicationTouchesNothing)
{
    radio_test::LoaderRig rig;
    rig.images.fm = radio_test::FakeImage(0);
    expectUntouched(rig, radio::RadioError::ImageMissing);
}

/// A patch with the wrong CRC is corrupt.
// uses-cert: stamp GOLD C003-90B3-342B-01F0
TEST(BootImages, CorruptPatchTouchesNothing)
{
    radio_test::LoaderRig rig;
    rig.images.patch.corrupt();
    expectUntouched(rig, radio::RadioError::ImageCorrupt);
}

/// An application with the wrong CRC is corrupt.
// uses-cert: stamp GOLD 0BF4-4356-4A5B-865C
TEST(BootImages, CorruptApplicationTouchesNothing)
{
    radio_test::LoaderRig rig;
    rig.images.fm.corrupt();
    expectUntouched(rig, radio::RadioError::ImageCorrupt);
}
