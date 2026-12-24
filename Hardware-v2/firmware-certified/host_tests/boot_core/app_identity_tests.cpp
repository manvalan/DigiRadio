// uses-cert: stamp-file GOLD 2693-7C72-31CC-5DC5
/// @file
/// Host tests of the serial number, of the EUI-64 text and of the firmware
/// version text.

#include <gtest/gtest.h>

#include "boot/app_identity.hpp"
#include "identity_test_constants.hpp"

namespace {

/// The serial number is the one of the legacy firmware: the last six bytes
/// of the EUI-64, in upper-case hexadecimal.
// uses-cert: stamp GOLD 6393-8E64-2557-02D6
TEST(SerialNumberTest, IsTheLegacySixBytes)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kSampleEui),
              boot_test::kSampleSerial);
}

/// An EUI-64 that was not read gives the legacy word.
// uses-cert: stamp GOLD 2568-7E36-1E2F-1463
TEST(SerialNumberTest, IsUnknownWhenNotRead)
{
    EXPECT_EQ(boot::serialNumberText(std::nullopt), boot_test::kUnreadSerial);
}

/// A blank memory is not a serial number.
// uses-cert: stamp GOLD 357B-7710-4F5C-F929
TEST(SerialNumberTest, IsUnknownWhenErasedOrZero)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kErasedEui),
              boot_test::kUnreadSerial);
    EXPECT_EQ(boot::serialNumberText(boot_test::kZeroEui),
              boot_test::kUnreadSerial);
}

/// One byte that differs makes the identifier real.
// uses-cert: stamp GOLD 4BE8-B008-73DA-AE94
TEST(SerialNumberTest, IsTheBytesReadWhenOnlyOneDiffers)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kAlmostZeroEui),
              boot_test::kAlmostZeroSerial);
    EXPECT_EQ(boot::serialNumberText(boot_test::kAlmostErasedEui),
              boot_test::kAlmostErasedSerial);
}

/// Blank means the whole EUI-64, not only the bytes of the serial.
// uses-cert: stamp GOLD EC78-F13E-16F4-578C
TEST(SerialNumberTest, JudgesBlankOnTheWholeEui)
{
    EXPECT_NE(boot::serialNumberText(boot_test::kFirstByteOnlyEui),
              boot_test::kUnreadSerial);
}

/// The type gives the same twelve digits as the legacy text.
// uses-cert: stamp GOLD C8A4-C3AE-BE79-3236
TEST(SerialNumberTypeTest, KeepsTheLegacyDigitsOfARealIdentifier)
{
    const auto serial =
        boot::SerialNumber::make(core::Eui64(boot_test::kSampleEui));

    ASSERT_TRUE(serial.has_value());
    EXPECT_EQ(serial->text(), boot_test::kSampleSerial);
}

/// A memory that does not answer has no serial number.
// uses-cert: stamp GOLD 3773-7A47-A5E5-757E
TEST(SerialNumberTypeTest, RefusesAnAllZeroIdentifier)
{
    const auto serial =
        boot::SerialNumber::make(core::Eui64(boot_test::kZeroEui));

    ASSERT_FALSE(serial.has_value());
    EXPECT_EQ(serial.error(), boot::SerialError::Blank);
}

/// An erased memory has no serial number.
// uses-cert: stamp GOLD B148-DC07-90DC-81C4
TEST(SerialNumberTypeTest, RefusesAnErasedIdentifier)
{
    const auto serial =
        boot::SerialNumber::make(core::Eui64(boot_test::kErasedEui));

    ASSERT_FALSE(serial.has_value());
    EXPECT_EQ(serial.error(), boot::SerialError::Blank);
}

/// One byte that differs from a blank memory is enough.
// uses-cert: stamp GOLD A5D6-6EE6-4C65-B623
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
// uses-cert: stamp GOLD F55A-4C67-A73F-5341
TEST(Eui64TextTest, IsTheWholeEuiInUpperCaseHexadecimal)
{
    EXPECT_EQ(boot::eui64Text(boot_test::kSampleEui),
              boot_test::kSampleEuiText);
}

/// An unread or blank identifier gives no eui64.
// uses-cert: stamp GOLD DECF-D15C-516F-BAE0
TEST(Eui64TextTest, IsEmptyWhenNotReadOrBlank)
{
    EXPECT_EQ(boot::eui64Text(std::nullopt), "");
    EXPECT_EQ(boot::eui64Text(boot_test::kErasedEui), "");
    EXPECT_EQ(boot::eui64Text(boot_test::kZeroEui), "");
}

/// The version is followed by the first digits of the ELF SHA-256.
// uses-cert: stamp GOLD 8EC3-7A84-3265-FC76
TEST(FirmwareTextTest, IsTheVersionAndTheShortSha)
{
    const boot::ImageIdentity image{boot_test::kSampleVersion,
                                    boot_test::kSampleSha};

    EXPECT_EQ(boot::firmwareText(image), boot_test::kSampleFw);
}

/// The SHA is cut to the documented number of digits.
// uses-cert: stamp GOLD 4D3B-79E2-2157-6C62
TEST(FirmwareTextTest, TruncatesTheShaToTheConstantLength)
{
    const std::string text =
        boot::firmwareText({"", boot_test::kSampleSha});

    EXPECT_EQ(text.size(), boot::kFwShaDigits + 1);
    EXPECT_EQ(text, boot_test::kShaOnlyFw);
}

/// A piece that was not read is left out, never made up.
// uses-cert: stamp GOLD D827-7C76-DA77-B257
TEST(FirmwareTextTest, LeavesOutWhatWasNotRead)
{
    EXPECT_EQ(boot::firmwareText({boot_test::kSampleVersion, std::nullopt}),
              boot_test::kSampleVersion);
    EXPECT_EQ(boot::firmwareText({}), "");
}

}  // namespace
