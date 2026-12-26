// uses-cert: stamp-file GOLD 6C91-4228-0076-51DD
/// @file
/// Host tests of the little-endian numbers of the core component.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "core/little_endian.hpp"
#include "core_test_constants.hpp"

// uses-cert: stamp GOLD 9370-65AA-ECAF-E38A
TEST(LittleEndian, AppendWritesTheLowestByteFirst)
{
    std::vector<std::uint8_t> out;
    core::appendU32Le(out, core_test::kLeValue);
    EXPECT_EQ(out, std::vector<std::uint8_t>(core_test::kLeBytes.begin(),
                                             core_test::kLeBytes.end()));
}

// uses-cert: stamp GOLD A393-F2E1-C26A-DE17
TEST(LittleEndian, AppendKeepsTheBytesAlreadyThere)
{
    std::vector<std::uint8_t> out{core_test::kLeLeadingByte};
    core::appendU32Le(out, core_test::kLeValue);
    ASSERT_EQ(out.size(), 1 + core_test::kLeBytes.size());
    EXPECT_EQ(out.front(), core_test::kLeLeadingByte);
}

// uses-cert: stamp GOLD 7C50-C02B-0B75-999C
TEST(LittleEndian, ReadTakesTheFirstByteAsTheLowest)
{
    EXPECT_EQ(core::readU32Le(core_test::kLeBytes, 0), core_test::kLeValue);
}

// uses-cert: stamp GOLD 310A-DB34-6D9C-B5AF
TEST(LittleEndian, RoundTripAtAnOffsetGivesTheValueBack)
{
    std::vector<std::uint8_t> out{core_test::kLeLeadingByte};
    core::appendU32Le(out, core_test::kLeHighBitsValue);
    EXPECT_EQ(core::readU32Le(out, core_test::kLeOffsetAfterLead),
              core_test::kLeHighBitsValue);
}

// uses-cert: stamp GOLD 8CE7-0547-5063-4E4F
TEST(LittleEndian, AShortIsWrittenLowestByteFirst)
{
    std::vector<std::uint8_t> out;
    core::appendU16Le(out, core_test::kLeShortValue);
    EXPECT_EQ(out,
              std::vector<std::uint8_t>(core_test::kLeShortBytes.begin(),
                                        core_test::kLeShortBytes.end()));
}

// uses-cert: stamp GOLD B9CC-8F60-98DE-0B34
TEST(LittleEndian, AShortIsReadAtItsOffset)
{
    std::vector<std::uint8_t> out{core_test::kLeLeadingByte};
    core::appendU16Le(out, core_test::kLeShortValue);
    EXPECT_EQ(core::readU16Le(out, core_test::kLeOffsetAfterLead),
              core_test::kLeShortValue);
}
