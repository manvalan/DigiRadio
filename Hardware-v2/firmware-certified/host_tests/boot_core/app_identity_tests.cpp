// uses-cert: stamp-file GOLD D58E-9768-A898-27CF
/// @file
/// Host tests of the serial number and of the members the app reads in the
/// health card.

#include <gtest/gtest.h>

#include "boot/app_identity.hpp"
#include "identity_test_constants.hpp"

namespace {

/// The serial number is the whole EUI-64 in upper-case hexadecimal.
// uses-cert: stamp GOLD 0960-95FF-BDF9-A532
TEST(SerialNumberTest, IsTheEuiInUpperCaseHexadecimal)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kSampleEui),
              boot_test::kSampleSerial);
}

/// An EUI-64 that was not read gives no serial number.
// uses-cert: stamp GOLD FD58-E05C-789D-46AC
TEST(SerialNumberTest, IsEmptyWhenNotRead)
{
    EXPECT_EQ(boot::serialNumberText(std::nullopt), "");
}

/// A blank EUI-64, erased or silent, gives no serial number.
// uses-cert: stamp GOLD 27CA-36EC-548E-02F5
TEST(SerialNumberTest, IsEmptyWhenBlank)
{
    EXPECT_EQ(boot::serialNumberText(boot_test::kErasedEui), "");
    EXPECT_EQ(boot::serialNumberText(boot_test::kZeroEui), "");
}

}  // namespace
