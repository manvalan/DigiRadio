// uses-cert: stamp-file GOLD F792-8CA9-730C-AB68
/// @file
/// Host tests of the serial number, of the EUI-64 text and of the firmware
/// version text.

#include <gtest/gtest.h>

#include "boot/app_identity.hpp"
#include "identity_test_constants.hpp"

namespace {

/// The serial number is the one of the legacy firmware: the last six bytes
/// of the EUI-64, in upper-case hexadecimal.
// uses-cert: stamp GOLD C929-F016-BAE3-1B06
TEST(SerialNumberTest, IsTheLegacySixBytes)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kSampleEui),
              boot_test::kSampleSerial);
}

/// An EUI-64 that was not read gives the legacy word.
// uses-cert: stamp GOLD A767-7A79-FFB1-81A4
TEST(SerialNumberTest, IsUnknownWhenNotRead)
{
    EXPECT_EQ(boot::serialNumberText(std::nullopt), boot_test::kUnreadSerial);
}

/// The legacy firmware sends blank bytes as they were read.
// uses-cert: stamp GOLD A24E-0ACC-6513-334A
TEST(SerialNumberTest, IsTheBytesReadWhenBlank)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kErasedEui),
              boot_test::kErasedSerial);
    EXPECT_EQ(boot::serialNumberText(boot_test::kZeroEui),
              boot_test::kZeroSerial);
}

/// The eui64 member is the whole identifier.
// uses-cert: stamp GOLD CC61-D540-71E9-6218
TEST(Eui64TextTest, IsTheWholeEuiInUpperCaseHexadecimal)
{
    EXPECT_EQ(boot::eui64Text(boot_test::kSampleEui),
              boot_test::kSampleEuiText);
}

/// An unread or blank identifier gives no eui64.
// uses-cert: stamp GOLD BEFC-4C0F-BA80-EBA4
TEST(Eui64TextTest, IsEmptyWhenNotReadOrBlank)
{
    EXPECT_EQ(boot::eui64Text(std::nullopt), "");
    EXPECT_EQ(boot::eui64Text(boot_test::kErasedEui), "");
    EXPECT_EQ(boot::eui64Text(boot_test::kZeroEui), "");
}

/// The version is followed by the first digits of the ELF SHA-256.
// uses-cert: stamp GOLD 5053-19B4-E08D-A32B
TEST(FirmwareTextTest, IsTheVersionAndTheShortSha)
{
    const boot::ImageIdentity image{boot_test::kSampleVersion,
                                    boot_test::kSampleSha};

    EXPECT_EQ(boot::firmwareText(image), boot_test::kSampleFw);
}

/// The SHA is cut to the documented number of digits.
// uses-cert: stamp GOLD DDAA-76F6-6C3A-F8E5
TEST(FirmwareTextTest, TruncatesTheShaToTheConstantLength)
{
    const std::string text =
        boot::firmwareText({"", boot_test::kSampleSha});

    EXPECT_EQ(text.size(), boot::kFwShaDigits + 1);
    EXPECT_EQ(text, boot_test::kShaOnlyFw);
}

/// A piece that was not read is left out, never made up.
// uses-cert: stamp GOLD 0A1F-2E67-8629-F225
TEST(FirmwareTextTest, LeavesOutWhatWasNotRead)
{
    EXPECT_EQ(boot::firmwareText({boot_test::kSampleVersion, std::nullopt}),
              boot_test::kSampleVersion);
    EXPECT_EQ(boot::firmwareText({}), "");
}

}  // namespace
