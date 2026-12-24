// uses-cert: stamp-file GOLD F9EA-0CEC-CFD4-3F68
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
// uses-cert: stamp GOLD DAF8-4870-5A7B-FD33
bool holds(const radio::SiCommand& command,
           const std::array<std::uint8_t, N>& expected)
{
    const auto bytes = command.bytes();
    return std::ranges::equal(bytes, expected);
}

}  // namespace

/// POWER_UP carries the crystal data in the order the chip reads it.
// uses-cert: stamp GOLD A6A5-646D-A3D0-6392
TEST(SiCommand, PowerUpHasTheDatasheetBytes)
{
    const auto command = radio::powerUp(radio_test::kCommandParams);
    EXPECT_TRUE(holds(command, radio_test::kPowerUpBytes));
}

/// The commands with no argument are the opcode and a zero byte.
// uses-cert: stamp GOLD 76D4-243D-7C1D-F9FE
TEST(SiCommand, CommandsWithoutArgumentsAreTwoBytes)
{
    EXPECT_TRUE(holds(radio::loadInit(), radio_test::kLoadInitBytes));
    EXPECT_TRUE(holds(radio::boot(), radio_test::kBootBytes));
    EXPECT_TRUE(holds(radio::getPartInfo(), radio_test::kGetPartInfoBytes));
    EXPECT_TRUE(holds(radio::getSysState(), radio_test::kGetSysStateBytes));
}

/// SET_PROPERTY sends the id and the value low byte first.
// uses-cert: stamp GOLD 1AF2-C638-468E-CCC8
TEST(SiCommand, SetPropertySendsLittleEndianFields)
{
    const auto command = radio::setProperty(radio::FrontEndProperties::slope(
        radio::FrontEndCalibration::fm()));
    EXPECT_TRUE(holds(command, radio_test::kSetPropertyBytes));
}

/// The longest command fills the buffer exactly: append() drops nothing.
// uses-cert: stamp GOLD BDA3-BE1C-0C7B-6E80
TEST(SiCommand, PowerUpFillsTheCommandExactly)
{
    const auto command = radio::powerUp(radio_test::kCommandParams);
    EXPECT_EQ(radio::kPowerUpBytes, radio_test::kLongestCommandBytes);
    EXPECT_EQ(radio::kMaxCommandBytes, radio_test::kLongestCommandBytes);
    EXPECT_EQ(command.bytes().size(), radio_test::kLongestCommandBytes);
}

/// A host load header is the opcode and three zero bytes.
// uses-cert: stamp GOLD C9A2-90C1-C18A-B937
TEST(SiCommand, HostLoadHeaderForTheLargestPayload)
{
    const auto header = radio::hostLoadHeader(
        radio_test::sizeOf(radio_test::kMaxPayload));
    ASSERT_TRUE(header.has_value());
    EXPECT_TRUE(holds(*header, radio_test::kHostLoadHeaderBytes));
}

/// A payload above the limit of the chip, or an empty one, is refused.
// uses-cert: stamp GOLD 796A-CFE0-D1CC-0F86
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
