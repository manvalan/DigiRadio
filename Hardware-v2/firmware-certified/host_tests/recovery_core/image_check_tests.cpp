// uses-cert: stamp-file GOLD 779A-3250-9704-7EAE
/// @file
/// Host tests of the checks of a downloaded recovery image.

#include <optional>

#include <gtest/gtest.h>

#include "image_fixtures.hpp"
#include "recovery/image_check.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;

/// Why the bytes are not the image of the entry.
// uses-cert: stamp GOLD 4949-1447-7E44-A293
std::optional<InstallRefusal> refusalOf(
    const recovery::RecoveryEntry& entry, const Bytes& image)
{
    const FakeSha256 sha;
    const auto verdict = recovery::ImageCheck::check(entry, image, sha);
    if (verdict) {
        return std::nullopt;
    }
    return verdict.error();
}

/// Why the image is refused when its own entry offers it.
// uses-cert: stamp GOLD CF73-B14F-B219-C67C
std::optional<InstallRefusal> refusalOf(const Bytes& image)
{
    return refusalOf(entryOf(image), image);
}

// uses-cert: stamp GOLD 187F-1667-B204-946D
TEST(ImageCheck, AcceptsTheImageOfTheEntry)
{
    EXPECT_EQ(refusalOf(recoveryImage()), std::nullopt);
}

// uses-cert: stamp GOLD 88FF-FED3-1092-3C38
TEST(ImageCheck, RefusesAShorterDownload)
{
    const Bytes image = recoveryImage();
    const Bytes cut(image.begin(), image.end() - 1);

    EXPECT_EQ(refusalOf(entryOf(image), cut), InstallRefusal::BadSize);
}

// uses-cert: stamp GOLD B1B5-8655-9A3C-E95C
TEST(ImageCheck, RefusesAChangedByte)
{
    const Bytes image = recoveryImage();
    Bytes changed = image;
    changed[kBodyByte] = kErased;

    EXPECT_EQ(refusalOf(entryOf(image), changed), InstallRefusal::Digest);
}

// uses-cert: stamp GOLD 94EB-886C-66E0-698F
TEST(ImageCheck, RefusesAWrongImageMagic)
{
    Bytes image = recoveryImage();
    image.front() = kBodyFill;

    EXPECT_EQ(refusalOf(image), InstallRefusal::NotApp);
}

// uses-cert: stamp GOLD E174-1F49-F44F-9B30
TEST(ImageCheck, RefusesAWrongDescriptorMagic)
{
    Bytes image = recoveryImage();
    image[kDescriptorAt] = kBodyFill;

    EXPECT_EQ(refusalOf(image), InstallRefusal::NotApp);
}

// uses-cert: stamp GOLD 9C28-8B7C-5319-0D17
TEST(ImageCheck, RefusesAnImageTooShortForADescriptor)
{
    const Bytes image(1, kImageMagicByte);

    EXPECT_EQ(refusalOf(image), InstallRefusal::NotApp);
}

// uses-cert: stamp GOLD AE2F-4957-3E58-9254
TEST(ImageCheck, RefusesAnImageWithoutTheMarker)
{
    Bytes image = recoveryImage();
    image[kMarkerAt] = kBodyFill;

    EXPECT_EQ(refusalOf(image), InstallRefusal::NotSafe);
}

}  // namespace
