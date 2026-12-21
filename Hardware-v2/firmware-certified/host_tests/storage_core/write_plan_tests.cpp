// uses-cert: stamp-file GOLD 6F1C-04CB-42E8-A4AC
/// @file
/// Host tests of the write plan.

#include <gtest/gtest.h>

#include <vector>

#include "storage/write_plan.hpp"
#include "storage/write_plan_constants.hpp"
#include "write_plan_test_constants.hpp"

namespace {

using platform::PlatformError;
using storage::FlashOp;
using storage::Geometry;
using storage::PlannedOp;
using Bytes = std::vector<std::uint8_t>;
using Plan = std::vector<PlannedOp>;

constexpr Geometry kSmall{storage_test::kSectorBytes,
                          storage_test::kPageBytes};

/// Data of the given size with every byte erased.
// uses-cert: stamp GOLD 6D3C-8B48-B5E8-8C1C
Bytes erased(std::size_t size)
{
    return Bytes(size, storage::kErasedByte);
}

/// Data of the given size with every byte programmed.
// uses-cert: stamp GOLD E129-0E06-9410-4811
Bytes programmed(std::size_t size)
{
    return Bytes(size, storage_test::kData);
}

/// Plan for data that the small geometry accepts.
// uses-cert: stamp GOLD FB78-B2A6-9712-7A22
Plan planFor(const Bytes& current, const Bytes& wanted)
{
    const auto plan = storage::planWrite({current, wanted, kSmall});
    EXPECT_TRUE(plan.has_value());
    return plan.value_or(Plan{});
}

/// Expects that the input is refused as a bad argument.
// uses-cert: stamp GOLD D37C-8FD5-FEC5-53DD
void expectRefused(const storage::PlanInput& input)
{
    const auto plan = storage::planWrite(input);
    ASSERT_FALSE(plan.has_value());
    EXPECT_EQ(plan.error(), PlatformError::BadArgument);
}

/// Erase of a sector.
// uses-cert: stamp GOLD D913-567F-B5A5-9767
PlannedOp erase(std::uint32_t sector)
{
    return {FlashOp::EraseSector, sector};
}

/// Program of a page.
// uses-cert: stamp GOLD 9163-1E9C-004B-4102
PlannedOp program(std::uint32_t page)
{
    return {FlashOp::ProgramPage, page};
}

}  // namespace

// uses-cert: stamp GOLD 36F9-3873-A8D2-D8A2
TEST(WritePlan, IdenticalDataPlansNothing)
{
    const Bytes data = programmed(storage_test::kTwoSectorsBytes);
    EXPECT_EQ(planFor(data, data), Plan{});
}

// uses-cert: stamp GOLD 9F7E-10CC-DDD2-184F
TEST(WritePlan, EmptyDataPlansNothing)
{
    EXPECT_EQ(planFor({}, {}), Plan{});
}

// uses-cert: stamp GOLD A89F-2AB4-C871-B18D
TEST(WritePlan, ErasedFlashProgramsOnlyThePagesThatDiffer)
{
    Bytes wanted = erased(storage_test::kTwoSectorsBytes);
    wanted[storage_test::kSecondPageByte] = storage_test::kData;
    EXPECT_EQ(planFor(erased(wanted.size()), wanted), Plan{program(1)});
}

// uses-cert: stamp GOLD 2C3F-7DFB-2813-5ECB
TEST(WritePlan, ClearingBitsNeedsNoErase)
{
    const Bytes current = programmed(storage_test::kSectorBytes);
    Bytes wanted = current;
    wanted[0] = storage_test::kLessBits;
    EXPECT_EQ(planFor(current, wanted), Plan{program(0)});
}

// uses-cert: stamp GOLD 634A-8B51-0E15-E3BF
TEST(WritePlan, SettingOneBitErasesAndProgramsTheWholeSector)
{
    const Bytes current = programmed(storage_test::kSectorBytes);
    Bytes wanted = current;
    wanted[0] = storage_test::kMoreBits;
    const Plan expected{erase(0), program(0), program(1)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD AC93-E8F2-BBF7-A160
TEST(WritePlan, PagesLeftErasedAreNotProgrammedAfterTheErase)
{
    const Bytes current = programmed(storage_test::kSectorBytes);
    Bytes wanted = erased(current.size());
    wanted[storage_test::kSecondPageByte] = storage_test::kData;
    const Plan expected{erase(0), program(1)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD 0495-8522-67AF-0D23
TEST(WritePlan, AWantedBlankSectorIsOnlyErased)
{
    const Bytes current = programmed(storage_test::kSectorBytes);
    EXPECT_EQ(planFor(current, erased(current.size())), Plan{erase(0)});
}

// uses-cert: stamp GOLD 1313-0F29-E524-FF4B
TEST(WritePlan, ASectorThatIsRightIsNotTouched)
{
    const Bytes current = programmed(storage_test::kTwoSectorsBytes);
    Bytes wanted = current;
    wanted[storage_test::kSecondSectorByte] = storage_test::kMoreBits;
    const Plan expected{erase(1), program(storage_test::kThirdPage),
                        program(storage_test::kFourthPage)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD B4E0-DFD2-255D-6EFF
TEST(WritePlan, OperationsAreOrderedByAddress)
{
    const Bytes current = programmed(storage_test::kTwoSectorsBytes);
    Bytes wanted = current;
    wanted[0] = storage_test::kLessBits;
    wanted[storage_test::kFourthPageByte] = storage_test::kLessBits;
    const Plan expected{program(0), program(storage_test::kFourthPage)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD 50E6-B00A-B975-50C5
TEST(WritePlan, APartialLastSectorStaysWithinTheData)
{
    const Bytes current = programmed(storage_test::kPartialBytes);
    Bytes wanted = current;
    wanted.back() = storage_test::kMoreBits;
    const Plan expected{erase(1), program(storage_test::kThirdPage),
                        program(storage_test::kFourthPage)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD 0650-86CD-988C-DAE2
TEST(WritePlan, APartialLastPageIsProgrammedWhenItDiffers)
{
    const Bytes current = erased(storage_test::kPartialBytes);
    Bytes wanted = current;
    wanted.back() = storage_test::kData;
    EXPECT_EQ(planFor(current, wanted),
              Plan{program(storage_test::kFourthPage)});
}

// uses-cert: stamp GOLD 5DDA-BB00-07A0-B8AE
TEST(WritePlan, DifferentSizesAreRefused)
{
    const Bytes current = erased(storage_test::kSectorBytes);
    const Bytes wanted = erased(storage_test::kTwoSectorsBytes);
    expectRefused({current, wanted, kSmall});
}

// uses-cert: stamp GOLD 72E7-473D-6A2B-4CC2
TEST(WritePlan, AZeroSectorSizeIsRefused)
{
    const Bytes data = erased(storage_test::kSectorBytes);
    expectRefused({data, data, {0, storage_test::kPageBytes}});
}

// uses-cert: stamp GOLD 21A9-784B-A507-B013
TEST(WritePlan, AZeroPageSizeIsRefused)
{
    const Bytes data = erased(storage_test::kSectorBytes);
    expectRefused({data, data, {storage_test::kSectorBytes, 0}});
}

// uses-cert: stamp GOLD 7BEF-C427-ADEF-A931
TEST(WritePlan, APageSizeThatDoesNotDivideTheSectorIsRefused)
{
    const Bytes data = erased(storage_test::kSectorBytes);
    expectRefused({data, data,
                   {storage_test::kSectorBytes,
                    storage_test::kUnevenPageBytes}});
}

// uses-cert: stamp GOLD BC51-DD8E-2243-78BB
TEST(WritePlan, TheBoardGeometryProgramsOnePageOfAnErasedSector)
{
    const Geometry board{storage::kSectorBytes, storage::kPageBytes};
    const Bytes current = erased(storage::kSectorBytes);
    Bytes wanted = current;
    wanted[storage::kPageBytes] = storage_test::kData;
    const auto plan = storage::planWrite({current, wanted, board});
    ASSERT_TRUE(plan.has_value());
    EXPECT_EQ(*plan, Plan{program(1)});
}
