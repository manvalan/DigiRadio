// uses-cert: stamp-file GOLD 6C7A-4BBD-4203-C010
/// @file
/// Host tests of the checks of a downloaded recovery image.

#include <optional>

#include <gtest/gtest.h>

#include "image_fixtures.hpp"
#include "install_fixtures.hpp"
#include "recovery/image_check.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;

/// Why the bytes are not the image of the entry.
// uses-cert: stamp GOLD 4D41-238A-4CF3-DF9C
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
// uses-cert: stamp GOLD 8332-B71F-8986-5CC1
std::optional<InstallRefusal> refusalOf(const Bytes& image)
{
    return refusalOf(entryOf(image), image);
}

// uses-cert: stamp GOLD 979C-7CB1-C101-8437
TEST(ImageCheck, AcceptsTheImageOfTheEntry)
{
    EXPECT_EQ(refusalOf(recoveryImage()), std::nullopt);
}

// uses-cert: stamp GOLD 6585-B04F-049C-5007
TEST(ImageCheck, RefusesAShorterDownload)
{
    const Bytes image = recoveryImage();
    const Bytes cut(image.begin(), image.end() - 1);

    EXPECT_EQ(refusalOf(entryOf(image), cut), InstallRefusal::BadSize);
}

// uses-cert: stamp GOLD D6C6-B07C-57F6-4D49
TEST(ImageCheck, RefusesAChangedByte)
{
    const Bytes image = recoveryImage();
    Bytes changed = image;
    changed[kBodyByte] = kErased;
    seal(changed);

    EXPECT_EQ(refusalOf(entryOf(image), changed), InstallRefusal::Digest);
}

// uses-cert: stamp GOLD 7F1F-D486-9599-812C
TEST(ImageCheck, RefusesAWrongImageMagic)
{
    Bytes image = recoveryImage();
    image.front() = kBodyFill;

    EXPECT_EQ(refusalOf(image), InstallRefusal::NotApp);
}

// uses-cert: stamp GOLD 747D-9070-2E2B-1241
TEST(ImageCheck, RefusesAWrongDescriptorMagic)
{
    Bytes image = recoveryImage();
    image[kDescriptorAt] = kBodyFill;

    EXPECT_EQ(refusalOf(image), InstallRefusal::NotApp);
}

// uses-cert: stamp GOLD 7BEC-4B35-96BC-A07E
TEST(ImageCheck, RefusesAnImageTooShortForADescriptor)
{
    const Bytes image(1, kImageMagicByte);

    EXPECT_EQ(refusalOf(image), InstallRefusal::NotApp);
}

// uses-cert: stamp GOLD 8599-F095-778A-58B9
TEST(ImageCheck, RefusesAnImageWithoutTheMarker)
{
    Bytes image = recoveryImage();
    image[kMarkerAt] = kBodyFill;

    EXPECT_EQ(refusalOf(image), InstallRefusal::NotSafe);
}

// uses-cert: stamp GOLD F57B-EC8C-1CE9-A9FB
TEST(ImageCheck, RefusesAnImageThatIsNotApproved)
{
    const Bytes image = recoveryImage();

    EXPECT_EQ(refusalOf(entryApproving(image, otherDigest()), image),
              InstallRefusal::NotListed);
}

// uses-cert: stamp GOLD 7F1C-707F-9BA2-5177
TEST(ImageCheck, DoesNotTakeTheFileDigestForAnApproval)
{
    const Bytes image = recoveryImage();

    EXPECT_EQ(refusalOf(entryApproving(image, fakeDigest(image)), image),
              InstallRefusal::NotListed);
}

// uses-cert: stamp GOLD 73E8-9A34-CD31-7A5E
TEST(ImageCheck, RefusesAnAppendedDigestThatIsNotOfTheContent)
{
    Bytes image = recoveryImage();
    image[kBodyByte] = kErased;

    EXPECT_EQ(refusalOf(entryApproving(image, trailingBytes(image)), image),
              InstallRefusal::Digest);
}

// uses-cert: stamp GOLD 9094-E4A3-CC6D-99CB
TEST(ImageCheck, RefusesAnImageThatSaysItHasNoDigest)
{
    Bytes image = recoveryImage();
    image[kHashAppendedAt] = kNoHash;
    seal(image);

    EXPECT_EQ(refusalOf(image), InstallRefusal::NoImageDigest);
}

// uses-cert: stamp GOLD 74E6-049A-3509-2A86
TEST(ImageCheck, RefusesBytesAfterTheDigest)
{
    Bytes image = recoveryImage();
    image.push_back(kBodyFill);

    EXPECT_EQ(refusalOf(image), InstallRefusal::NoImageDigest);
}

// uses-cert: stamp GOLD FC04-2625-E69D-4ADC
TEST(ImageCheck, RefusesASegmentThatRunsPastTheFile)
{
    Bytes image = recoveryImage();
    image[kSegmentLengthAt + kHighByte] = kHugeLengthByte;

    EXPECT_EQ(refusalOf(image), InstallRefusal::NoImageDigest);
}

// uses-cert: stamp GOLD 53C5-A439-C699-E6A1
TEST(ImageCheck, ReadsNoSegmentHeaderPastTheFile)
{
    Bytes image = recoveryImage();
    image[kSegmentCountAt] = kTwoSegments;
    image[kSegmentLengthAt + kHighByte] = kHugeLengthByte;

    EXPECT_EQ(refusalOf(image), InstallRefusal::NoImageDigest);
}

}  // namespace
