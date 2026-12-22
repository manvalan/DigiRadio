// uses-cert: stamp-file GOLD BBB3-3DC4-BC3B-8997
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

/// A blank memory is not a serial number.
// uses-cert: stamp GOLD AE78-7C45-C71B-DB75
TEST(SerialNumberTest, IsUnknownWhenErasedOrZero)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kErasedEui),
              boot_test::kUnreadSerial);
    EXPECT_EQ(boot::serialNumberText(boot_test::kZeroEui),
              boot_test::kUnreadSerial);
}

/// One byte that differs makes the identifier real.
// uses-cert: stamp GOLD FB16-78AB-62FB-0DF7
TEST(SerialNumberTest, IsTheBytesReadWhenOnlyOneDiffers)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kAlmostZeroEui),
              boot_test::kAlmostZeroSerial);
    EXPECT_EQ(boot::serialNumberText(boot_test::kAlmostErasedEui),
              boot_test::kAlmostErasedSerial);
}

/// Blank means the whole EUI-64, not only the bytes of the serial.
// uses-cert: stamp GOLD E475-D306-22A3-8A37
TEST(SerialNumberTest, JudgesBlankOnTheWholeEui)
{
    EXPECT_NE(boot::serialNumberText(boot_test::kFirstByteOnlyEui),
              boot_test::kUnreadSerial);
}

/// The type gives the same twelve digits as the legacy text.
// uses-cert: stamp GOLD B5F3-5E88-2512-117C
TEST(SerialNumberTypeTest, KeepsTheLegacyDigitsOfARealIdentifier)
{
    const auto serial =
        boot::SerialNumber::make(core::Eui64(boot_test::kSampleEui));

    ASSERT_TRUE(serial.has_value());
    EXPECT_EQ(serial->text(), boot_test::kSampleSerial);
}

/// A memory that does not answer has no serial number.
// uses-cert: stamp GOLD 68BB-99DD-A40E-A216
TEST(SerialNumberTypeTest, RefusesAnAllZeroIdentifier)
{
    const auto serial =
        boot::SerialNumber::make(core::Eui64(boot_test::kZeroEui));

    ASSERT_FALSE(serial.has_value());
    EXPECT_EQ(serial.error(), boot::SerialError::Blank);
}

/// An erased memory has no serial number.
// uses-cert: stamp GOLD 054B-5A0D-4957-8F96
TEST(SerialNumberTypeTest, RefusesAnErasedIdentifier)
{
    const auto serial =
        boot::SerialNumber::make(core::Eui64(boot_test::kErasedEui));

    ASSERT_FALSE(serial.has_value());
    EXPECT_EQ(serial.error(), boot::SerialError::Blank);
}

/// One byte that differs from a blank memory is enough.
// uses-cert: stamp GOLD 4E99-2B08-740E-44EC
TEST(SerialNumberTypeTest, AcceptsAnIdentifierThatDiffersInOneByte)
{
    const auto nearZero =
        boot::SerialNumber::make(core::Eui64(boot_test::kAlmostZeroEui));
    const auto nearErased =
        boot::SerialNumber::make(core::Eui64(boot_test::kAlmostErasedEui));

    ASSERT_TRUE(nearZero.has_value());
    ASSERT_TRUE(nearErased.has_value());
    EXPECT_EQ(nearZero->text(), boot_test::kAlmostZeroSerial);
    EXPECT_EQ(nearErased->text(), boot_test::kAlmostErasedSerial);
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
