// uses-cert: stamp-file GOLD 4D64-C6DD-2C7C-6C1C
/// @file
/// Host tests of the image check that precedes a boot.

#include <gtest/gtest.h>

#include "boot_rig.hpp"

namespace {

/// Expects the boot to fail this way without touching the chip.
// uses-cert: stamp GOLD D8E1-84C0-55B5-E903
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
// uses-cert: stamp GOLD 1E02-3CAA-D7DA-549A
TEST(BootImages, MissingApplicationTouchesNothing)
{
    radio_test::LoaderRig rig;
    rig.images.fm = radio_test::FakeImage(0);
    expectUntouched(rig, radio::RadioError::ImageMissing);
}

/// A patch with the wrong CRC is corrupt.
// uses-cert: stamp GOLD 05EF-6003-6A7F-3987
TEST(BootImages, CorruptPatchTouchesNothing)
{
    radio_test::LoaderRig rig;
    rig.images.patch.corrupt();
    expectUntouched(rig, radio::RadioError::ImageCorrupt);
}

/// An application with the wrong CRC is corrupt.
// uses-cert: stamp GOLD 1CA4-014B-7A22-25B0
TEST(BootImages, CorruptApplicationTouchesNothing)
{
    radio_test::LoaderRig rig;
    rig.images.fm.corrupt();
    expectUntouched(rig, radio::RadioError::ImageCorrupt);
}
