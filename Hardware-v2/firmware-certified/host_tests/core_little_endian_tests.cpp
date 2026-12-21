// uses-cert: stamp-file GOLD DB35-D527-3D66-9C26
/// @file
/// Host tests of the little-endian numbers of the core component.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "core/little_endian.hpp"
#include "core_test_constants.hpp"

// uses-cert: stamp GOLD B69E-BB96-9ECD-95C9
TEST(LittleEndian, AppendWritesTheLowestByteFirst)
{
    std::vector<std::uint8_t> out;
    core::appendU32Le(out, core_test::kLeValue);
    EXPECT_EQ(out, std::vector<std::uint8_t>(core_test::kLeBytes.begin(),
                                             core_test::kLeBytes.end()));
}

// uses-cert: stamp GOLD 1EE5-C097-EFB0-2A41
TEST(LittleEndian, AppendKeepsTheBytesAlreadyThere)
{
    std::vector<std::uint8_t> out{core_test::kLeLeadingByte};
    core::appendU32Le(out, core_test::kLeValue);
    ASSERT_EQ(out.size(), 1 + core_test::kLeBytes.size());
    EXPECT_EQ(out.front(), core_test::kLeLeadingByte);
}

// uses-cert: stamp GOLD 98D3-3EBC-F5F0-5645
TEST(LittleEndian, ReadTakesTheFirstByteAsTheLowest)
{
    EXPECT_EQ(core::readU32Le(core_test::kLeBytes, 0), core_test::kLeValue);
}

// uses-cert: stamp GOLD 2BEA-6B93-D6D7-1E87
TEST(LittleEndian, RoundTripAtAnOffsetGivesTheValueBack)
{
    std::vector<std::uint8_t> out{core_test::kLeLeadingByte};
    core::appendU32Le(out, core_test::kLeHighBitsValue);
    EXPECT_EQ(core::readU32Le(out, core_test::kLeOffsetAfterLead),
              core_test::kLeHighBitsValue);
}
