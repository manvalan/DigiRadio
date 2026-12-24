// uses-cert: stamp-file GOLD D205-A849-25E3-45B4
/// @file
/// Host tests of the choice between the copies of the images.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "fake_flash_reader.hpp"
#include "fake_u3_store.hpp"
#include "image_test_constants.hpp"
#include "radio/chosen_images.hpp"
#include "radio/image_verifier.hpp"

namespace {

using radio::FallbackReason;
using radio::SourceChoice;
using radio::SourcePriority;

/// The two copies, both valid, and U3 mounted.
// uses-cert: stamp GOLD BDC2-5C56-7CC8-2FE4
struct Copies {
    /// The store in the flash of the ESP32.
    radio_test::FakeFlashReader internal;
    /// The file on U3.
    radio_test::FakeU3Store u3;

    /// Mounts the file on U3.
    // uses-cert: stamp GOLD CBE4-ECFC-6AEC-C8DD
    Copies() { u3.why.reset(); }

    /// The choice over these copies.
    // uses-cert: stamp GOLD 4A6F-67D3-9D56-B61F
    [[nodiscard]] radio::ChosenImages choice(SourcePriority priority)
    {
        return radio::ChosenImages({internal, u3}, priority);
    }
};

/// Whether the image can be loaded, or why not.
// uses-cert: stamp GOLD 240C-DAE6-B078-3AFC
radio::RadioStatus check(const radio::IImageSource& image)
{
    std::array<std::uint8_t, radio_test::kImageSizes[0]> scratch{};
    return radio::ImageVerifier::verify(image, scratch);
}

}  // namespace

/// With the internal copy first and valid, U3 is not used.
// uses-cert: stamp GOLD C483-BFA0-4B87-D9E1
TEST(ChosenImages, TakesTheInternalCopyFirstByPriority)
{
    Copies copies;
    radio::ChosenImages chosen = copies.choice(SourcePriority::InternalFirst);
    const radio::ImagesReport& report = chosen.choose();
    EXPECT_EQ(report.source, SourceChoice::internal(FallbackReason::Priority));
    EXPECT_EQ(report.store.state, radio::StoreState::Valid);
}

/// A valid file on U3 is read by the boot when U3 comes first.
// uses-cert: stamp GOLD A22C-C26A-5C8F-022A
TEST(ChosenImages, ReadsAValidFileOnU3)
{
    Copies copies;
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    EXPECT_EQ(chosen.choose().source, SourceChoice::u3());
    copies.u3.file.flip(radio_test::kImageOffsets[0]);
    EXPECT_FALSE(check(chosen.images().patch).has_value());
    EXPECT_TRUE(check(chosen.images().fm).has_value());
}

/// Without a volume the internal copy is used, and it says so.
// uses-cert: stamp GOLD D419-829C-270A-FF3D
TEST(ChosenImages, SaysThatNoVolumeIsMounted)
{
    Copies copies;
    copies.u3.why = FallbackReason::NotMounted;
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    EXPECT_EQ(chosen.choose().source,
              SourceChoice::internal(FallbackReason::NotMounted));
    EXPECT_TRUE(check(chosen.images().patch).has_value());
}

/// A file that is not there is named as missing.
// uses-cert: stamp GOLD 8ED4-2952-2350-47CB
TEST(ChosenImages, SaysThatTheFileIsMissing)
{
    Copies copies;
    copies.u3.why = FallbackReason::FileMissing;
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    EXPECT_EQ(chosen.choose().source,
              SourceChoice::internal(FallbackReason::FileMissing));
}

/// A file without a valid header is not used.
// uses-cert: stamp GOLD 835C-3E60-87E6-C500
TEST(ChosenImages, RefusesAFileWithoutHeader)
{
    Copies copies;
    copies.u3.file.erase();
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    EXPECT_EQ(chosen.choose().source,
              SourceChoice::internal(FallbackReason::HeaderBad));
}

/// A file whose image lost its CRC is not used.
// uses-cert: stamp GOLD DBD8-10A5-B7B4-B8A4
TEST(ChosenImages, RefusesAFileWithABadImage)
{
    Copies copies;
    copies.u3.file.flip(radio_test::kImageOffsets[2]);
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    const radio::ImagesReport& report = chosen.choose();
    EXPECT_EQ(report.source, SourceChoice::internal(FallbackReason::CrcBad));
    EXPECT_EQ(report.store.state, radio::StoreState::Valid);
}

/// With a broken internal store, U3 rescues the boot.
// uses-cert: stamp GOLD 7E99-234A-3C7B-B437
TEST(ChosenImages, TakesU3WhenTheInternalStoreIsBroken)
{
    Copies copies;
    copies.internal.erase();
    radio::ChosenImages chosen = copies.choice(SourcePriority::InternalFirst);
    EXPECT_EQ(chosen.choose().source, SourceChoice::u3());
    EXPECT_TRUE(check(chosen.images().dab).has_value());
}

/// With both copies broken, the internal one is reported with U3's reason.
// uses-cert: stamp GOLD CAFE-238F-7348-55AA
TEST(ChosenImages, ReportsTheBrokenInternalStoreWhenBothFail)
{
    Copies copies;
    copies.internal.erase();
    copies.u3.why = FallbackReason::NotMounted;
    radio::ChosenImages chosen = copies.choice(SourcePriority::InternalFirst);
    const radio::ImagesReport& report = chosen.choose();
    EXPECT_EQ(report.source,
              SourceChoice::internal(FallbackReason::NotMounted));
    EXPECT_EQ(report.store.state, radio::StoreState::Absent);
}

/// A boot from U3 that found a corrupt image goes to the internal copy.
// uses-cert: stamp GOLD 027A-FFAB-42A0-998B
TEST(ChosenImages, FallsBackAfterACorruptImageOnU3)
{
    Copies copies;
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    static_cast<void>(chosen.choose());
    copies.u3.file.flip(radio_test::kImageOffsets[0]);
    EXPECT_TRUE(chosen.fallBack(radio::RadioError::ImageCorrupt));
    EXPECT_EQ(chosen.report().source,
              SourceChoice::internal(FallbackReason::CrcBad));
    EXPECT_TRUE(check(chosen.images().patch).has_value());
}

/// A missing image on U3 is a header that no longer holds.
// uses-cert: stamp GOLD 8695-92CB-820A-6257
TEST(ChosenImages, FallsBackAfterAMissingImageOnU3)
{
    Copies copies;
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    static_cast<void>(chosen.choose());
    EXPECT_TRUE(chosen.fallBack(radio::RadioError::ImageMissing));
    EXPECT_EQ(chosen.report().source,
              SourceChoice::internal(FallbackReason::HeaderBad));
}

/// A bus failure is the file's only when U3 can no longer be read.
// uses-cert: stamp GOLD FD4C-8EF8-5825-38DF
TEST(ChosenImages, FallsBackOnABusFailureOnlyWhenU3IsUnreadable)
{
    Copies copies;
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    static_cast<void>(chosen.choose());
    EXPECT_FALSE(chosen.fallBack(radio::RadioError::Bus));
    EXPECT_EQ(chosen.report().source, SourceChoice::u3());
    copies.u3.why = FallbackReason::ReadFailed;
    EXPECT_TRUE(chosen.fallBack(radio::RadioError::Bus));
    EXPECT_EQ(chosen.report().source,
              SourceChoice::internal(FallbackReason::ReadFailed));
}

/// A failure of the chip is not one of the images.
// uses-cert: stamp GOLD CB0F-7D09-A2CF-4A39
TEST(ChosenImages, KeepsU3AfterAFailureOfTheChip)
{
    Copies copies;
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    static_cast<void>(chosen.choose());
    EXPECT_FALSE(chosen.fallBack(radio::RadioError::Timeout));
    EXPECT_EQ(chosen.report().source, SourceChoice::u3());
}

/// A boot from the internal copy has nothing to fall back to.
// uses-cert: stamp GOLD 918E-4C8D-E62C-2788
TEST(ChosenImages, DoesNotFallBackFromTheInternalCopy)
{
    Copies copies;
    radio::ChosenImages chosen = copies.choice(SourcePriority::InternalFirst);
    static_cast<void>(chosen.choose());
    EXPECT_FALSE(chosen.fallBack(radio::RadioError::ImageCorrupt));
    EXPECT_EQ(chosen.report().source,
              SourceChoice::internal(FallbackReason::Priority));
}

/// Every choice is made again: a file mounted later is taken.
// uses-cert: stamp GOLD 66B5-655C-1616-D8FA
TEST(ChosenImages, TakesAFileMountedAfterAnEarlierChoice)
{
    Copies copies;
    copies.u3.why = FallbackReason::NotMounted;
    radio::ChosenImages chosen = copies.choice(SourcePriority::U3First);
    static_cast<void>(chosen.choose());
    copies.u3.why.reset();
    EXPECT_EQ(chosen.choose().source, SourceChoice::u3());
}
