// uses-cert: stamp-file GOLD 8329-9A0F-4F5F-3361
/// @file
/// Host tests of the bytes of the Si4684 commands.

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "store_test_values.hpp"
#include "radio/front_end_properties.hpp"
#include "radio/si_command.hpp"
#include "crystal_command_values.hpp"
#include "radio_test_constants.hpp"
#include "store_test_constants.hpp"

namespace {

/// True when the command holds exactly the expected bytes.
template <std::size_t N>
// uses-cert: stamp GOLD 3579-A00B-AF54-7A3A
bool holds(const radio::SiCommand& command,
           const std::array<std::uint8_t, N>& expected)
{
    const auto bytes = command.bytes();
    return std::ranges::equal(bytes, expected);
}

}  // namespace

/// POWER_UP carries the crystal data in the order the chip reads it.
// uses-cert: stamp GOLD E7B5-E8BF-3AF0-97A2
TEST(SiCommand, PowerUpHasTheDatasheetBytes)
{
    const auto command = radio::powerUp(radio_test::kCommandParams);
    EXPECT_TRUE(holds(command, radio_test::kPowerUpBytes));
}

/// The commands with no argument are the opcode and a zero byte.
// uses-cert: stamp GOLD 5AF9-3F5B-9503-4D6F
TEST(SiCommand, CommandsWithoutArgumentsAreTwoBytes)
{
    EXPECT_TRUE(holds(radio::loadInit(), radio_test::kLoadInitBytes));
    EXPECT_TRUE(holds(radio::boot(), radio_test::kBootBytes));
    EXPECT_TRUE(holds(radio::getPartInfo(), radio_test::kGetPartInfoBytes));
    EXPECT_TRUE(holds(radio::getSysState(), radio_test::kGetSysStateBytes));
}

/// SET_PROPERTY sends the id and the value low byte first.
// uses-cert: stamp GOLD 9145-877A-C044-3BDD
TEST(SiCommand, SetPropertySendsLittleEndianFields)
{
    const auto command = radio::setProperty(radio::FrontEndProperties::slope(
        radio::FrontEndCalibration::fm()));
    EXPECT_TRUE(holds(command, radio_test::kSetPropertyBytes));
}

/// The longest command fills the buffer exactly: append() drops nothing.
// uses-cert: stamp GOLD 2945-A2C1-84A9-6F59
TEST(SiCommand, PowerUpFillsTheCommandExactly)
{
    const auto command = radio::powerUp(radio_test::kCommandParams);
    EXPECT_EQ(radio::kPowerUpBytes, radio_test::kLongestCommandBytes);
    EXPECT_EQ(radio::kMaxCommandBytes, radio_test::kLongestCommandBytes);
    EXPECT_EQ(command.bytes().size(), radio_test::kLongestCommandBytes);
}

/// A host load header is the opcode and three zero bytes.
// uses-cert: stamp GOLD F676-F3EB-DF37-4887
TEST(SiCommand, HostLoadHeaderForTheLargestPayload)
{
    const auto header = radio::hostLoadHeader(
        radio_test::sizeOf(radio_test::kMaxPayload));
    ASSERT_TRUE(header.has_value());
    EXPECT_TRUE(holds(*header, radio_test::kHostLoadHeaderBytes));
}

/// A payload above the limit of the chip, or an empty one, is refused.
// uses-cert: stamp GOLD E8F3-034C-77DF-ECF3
TEST(SiCommand, HostLoadRefusesBadPayloadSizes)
{
    const auto big = radio::hostLoadHeader(
        radio_test::sizeOf(radio_test::kTooBigPayload));
    ASSERT_FALSE(big.has_value());
    EXPECT_EQ(big.error(), radio::RadioError::BadArgument);
    const auto none = radio::hostLoadHeader(radio_test::sizeOf(0));
    ASSERT_FALSE(none.has_value());
    EXPECT_EQ(none.error(), radio::RadioError::BadArgument);
}
