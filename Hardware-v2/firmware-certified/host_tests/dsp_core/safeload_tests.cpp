// uses-cert: stamp-file GOLD 5555-5761-1CA1-ED1E
/// @file
/// Host tests of the safeload plan of the ADAU1452 (Table 62).

#include <cstddef>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "dsp/safeload.hpp"
#include "dsp_test_constants.hpp"

namespace {

/// Plans a safeload of the first `count` test words.
// uses-cert: stamp GOLD 1130-48C6-E9A7-9301
auto planFirst(std::size_t count)
{
    const std::span words{dsp::test::kSafeloadWords6};
    return dsp::planSafeload(dsp::test::kSafeloadParameter,
                             words.first(count));
}

/// Checks one planned write.
// uses-cert: stamp GOLD 9AD3-A77B-0B0E-BCB8
void expectWrite(const dsp::CellWrite& write, std::size_t address,
                 std::int32_t value)
{
    EXPECT_EQ(write.address, address);
    EXPECT_EQ(write.value, value);
}

}  // namespace

/// Data slots first, then the target address, the count last.
// uses-cert: stamp GOLD 5D64-4FEA-5ABA-C817
TEST(Safeload, DataThenTargetThenCountLast)
{
    const auto plan = planFirst(dsp::test::kThreeWords);
    ASSERT_TRUE(plan);
    const auto writes = plan->writes();
    ASSERT_GE(writes.size(), 2U);
    const auto target = writes[writes.size() - 2];
    expectWrite(target, dsp::test::kSafeloadTargetAddress,
                dsp::test::kSafeloadParameter);
    EXPECT_EQ(writes.back().address, dsp::test::kSafeloadCountAddress);
}

/// Only the given slots are written: 3 words make 5 writes.
// uses-cert: stamp GOLD 25D8-FC26-EF27-35ED
TEST(Safeload, OnlyGivenSlotsAreWritten)
{
    const auto plan = planFirst(dsp::test::kThreeWords);
    ASSERT_TRUE(plan);
    const auto writes = plan->writes();
    ASSERT_EQ(writes.size(), dsp::test::kThreeWords + 2);
    for (std::size_t i = 0; i < dsp::test::kThreeWords; ++i) {
        expectWrite(writes[i], dsp::test::kSafeloadDataAddress + i,
                    dsp::test::kSafeloadWords6[i]);
    }
}

/// The count register receives the number of words, from 1 to 5.
// uses-cert: stamp GOLD 1F43-D43F-C757-C7ED
TEST(Safeload, CountEqualsTheNumberOfWords)
{
    for (std::size_t n = 1; n <= dsp::test::kSafeloadWords; ++n) {
        const auto plan = planFirst(n);
        ASSERT_TRUE(plan);
        ASSERT_EQ(plan->writes().size(), n + 2);
        expectWrite(plan->writes().back(), dsp::test::kSafeloadCountAddress,
                    static_cast<std::int32_t>(n));
    }
}

/// No word and six words are refused.
// uses-cert: stamp GOLD 6037-1B7B-8302-8AB7
TEST(Safeload, ZeroAndSixWordsAreRefused)
{
    for (const std::size_t n : {std::size_t{0},
                                dsp::test::kSafeloadWords6.size()}) {
        const auto plan = planFirst(n);
        ASSERT_FALSE(plan);
        EXPECT_EQ(plan.error(), dsp::DspError::BadArgument);
    }
}

/// Cells go out big-endian, in two's complement.
// uses-cert: stamp GOLD D763-3283-3E26-3762
TEST(Safeload, CellBytesAreBigEndian)
{
    EXPECT_EQ(dsp::cellBytes(dsp::test::kPositiveCell),
              dsp::test::kPositiveCellBytes);
    EXPECT_EQ(dsp::cellBytes(dsp::test::kMinusOneCell),
              dsp::test::kMinusOneCellBytes);
    EXPECT_EQ(dsp::cellBytes(dsp::test::kUnityCell),
              dsp::test::kUnityCellBytes);
}
