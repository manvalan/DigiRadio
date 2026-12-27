// uses-cert: stamp-file GOLD 3FDA-014C-B9F4-76C1
/// @file
/// Host tests of the addresses, the words and the read commands of the
/// trial image of the Si4684.

#include <algorithm>
#include <cstdint>

#include <gtest/gtest.h>

#include "radio/property_address.hpp"
#include "radio/property_reply.hpp"
#include "radio/si_command.hpp"
#include "trial_test_constants.hpp"

namespace {

/// The reply parsed from raw bytes the test holds.
template <typename Raw>
// uses-cert: stamp GOLD 66C6-0B7E-5E98-BAF3
radio::SiReply replyOf(const Raw& raw)
{
    return radio::SiReply::parse(raw).value();
}

}  // namespace

/// Every protected address is refused for a write and kept for a read.
// uses-cert: stamp GOLD 824B-0BAF-186B-D5A0
TEST(PropertyAddress, ProtectedAreReadOnly)
{
    for (const std::uint16_t raw : trial_test::kProtected) {
        const auto write = radio::PropertyAddress::writable(raw);
        ASSERT_FALSE(write.has_value());
        EXPECT_EQ(write.error(), radio::TrialError::Protected);
        EXPECT_EQ(radio::PropertyAddress::readable(raw).raw(), raw);
    }
}

/// The neighbours of the protected ones are free to write.
// uses-cert: stamp GOLD ED90-9E68-0228-1586
TEST(PropertyAddress, OthersAreWritable)
{
    EXPECT_TRUE(radio::PropertyAddress::writable(trial_test::kNextToProtected)
                    .has_value());
    const auto free =
        radio::PropertyAddress::writable(trial_test::kFreeAddress);
    ASSERT_TRUE(free.has_value());
    EXPECT_EQ(free->raw(), trial_test::kFreeAddress);
}

/// SET_PROPERTY of a raw property carries its address and word.
// uses-cert: stamp GOLD F778-5735-1D8E-91F0
TEST(PropertyAddress, RawPropertyKeepsAddressAndWord)
{
    const auto address =
        radio::PropertyAddress::writable(trial_test::kFreeAddress).value();
    const radio::Property property = radio::RawProperties::of(
        address, radio::PropertyWord(trial_test::kWord));
    EXPECT_EQ(std::to_underlying(property.id()), trial_test::kFreeAddress);
    EXPECT_EQ(std::to_integer<std::uint16_t>(property.value().low()) |
                  (std::to_integer<std::uint16_t>(property.value().high())
                   << radio::kBitsPerByte),
              trial_test::kWord);
}

/// GET_PROPERTY and TEST_GET_RSSI have the bytes of AN649.
// uses-cert: stamp GOLD A419-C22B-8C77-EACE
TEST(PropertyReply, CommandsHaveTheDatasheetBytes)
{
    const auto address =
        radio::PropertyAddress::readable(trial_test::kFreeAddress);
    EXPECT_TRUE(std::ranges::equal(radio::getProperty(address).bytes(),
                                   trial_test::kGetPropertyBytes));
    EXPECT_TRUE(std::ranges::equal(radio::testGetRssi().bytes(),
                                   trial_test::kTestGetRssiBytes));
}

/// The value of a property and the fine RSSI come from RESP4-5.
// uses-cert: stamp GOLD 13C5-E429-DCDD-E3A8
TEST(PropertyReply, ReadsTheWordLowByteFirst)
{
    const auto word = radio::parsePropertyReply(replyOf(
        trial_test::kWordReply));
    ASSERT_TRUE(word.has_value());
    EXPECT_EQ(word->raw(), trial_test::kWord);
    const auto rssi = radio::parseTestRssi(replyOf(
        trial_test::kNegativeRssiReply));
    ASSERT_TRUE(rssi.has_value());
    EXPECT_EQ(rssi->q8, trial_test::kNegativeRssiQ8);
}

/// A reply without the two bytes is BadReply.
// uses-cert: stamp GOLD 1077-C43B-CC48-8EBC
TEST(PropertyReply, ShortReplyIsBad)
{
    const radio::SiReply reply = replyOf(trial_test::kShortReply);
    EXPECT_EQ(radio::parsePropertyReply(reply).error(),
              radio::RadioError::BadReply);
    EXPECT_EQ(radio::parseTestRssi(reply).error(),
              radio::RadioError::BadReply);
}
