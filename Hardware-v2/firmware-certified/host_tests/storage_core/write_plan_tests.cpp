// uses-cert: stamp-file GOLD 22FD-8D16-202B-52F6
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
// uses-cert: stamp GOLD A353-552C-95EA-42AE
Bytes erased(std::size_t size)
{
    return Bytes(size, storage::kErasedByte);
}

/// Data of the given size with every byte programmed.
// uses-cert: stamp GOLD A507-2330-B5E9-3B9B
Bytes programmed(std::size_t size)
{
    return Bytes(size, storage_test::kData);
}

/// Plan for data that the small geometry accepts.
// uses-cert: stamp GOLD 659C-A7EF-B212-27B4
Plan planFor(const Bytes& current, const Bytes& wanted)
{
    const auto plan = storage::planWrite({current, wanted, kSmall});
    EXPECT_TRUE(plan.has_value());
    return plan.value_or(Plan{});
}

/// Expects that the input is refused as a bad argument.
// uses-cert: stamp GOLD 7D1C-60C6-2EA8-F0F3
void expectRefused(const storage::PlanInput& input)
{
    const auto plan = storage::planWrite(input);
    ASSERT_FALSE(plan.has_value());
    EXPECT_EQ(plan.error(), PlatformError::BadArgument);
}

/// Erase of a sector.
// uses-cert: stamp GOLD C29E-E4AD-BFAC-DC0E
PlannedOp erase(std::uint32_t sector)
{
    return {FlashOp::EraseSector, sector};
}

/// Program of a page.
// uses-cert: stamp GOLD D950-35C7-FB4D-36B5
PlannedOp program(std::uint32_t page)
{
    return {FlashOp::ProgramPage, page};
}

}  // namespace

// uses-cert: stamp GOLD E939-2D0C-DB5F-263C
TEST(WritePlan, IdenticalDataPlansNothing)
{
    const Bytes data = programmed(storage_test::kTwoSectorsBytes);
    EXPECT_EQ(planFor(data, data), Plan{});
}

// uses-cert: stamp GOLD BBD0-BA1D-6392-A6C6
TEST(WritePlan, EmptyDataPlansNothing)
{
    EXPECT_EQ(planFor({}, {}), Plan{});
}

// uses-cert: stamp GOLD E611-0CDE-0076-5DFE
TEST(WritePlan, ErasedFlashProgramsOnlyThePagesThatDiffer)
{
    Bytes wanted = erased(storage_test::kTwoSectorsBytes);
    wanted[storage_test::kSecondPageByte] = storage_test::kData;
    EXPECT_EQ(planFor(erased(wanted.size()), wanted), Plan{program(1)});
}

// uses-cert: stamp GOLD 7A78-E628-6B87-B1F8
TEST(WritePlan, ClearingBitsNeedsNoErase)
{
    const Bytes current = programmed(storage_test::kSectorBytes);
    Bytes wanted = current;
    wanted[0] = storage_test::kLessBits;
    EXPECT_EQ(planFor(current, wanted), Plan{program(0)});
}

// uses-cert: stamp GOLD C207-7396-C4E6-EE83
TEST(WritePlan, SettingOneBitErasesAndProgramsTheWholeSector)
{
    const Bytes current = programmed(storage_test::kSectorBytes);
    Bytes wanted = current;
    wanted[0] = storage_test::kMoreBits;
    const Plan expected{erase(0), program(0), program(1)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD D6A5-2AF3-F09B-A89B
TEST(WritePlan, PagesLeftErasedAreNotProgrammedAfterTheErase)
{
    const Bytes current = programmed(storage_test::kSectorBytes);
    Bytes wanted = erased(current.size());
    wanted[storage_test::kSecondPageByte] = storage_test::kData;
    const Plan expected{erase(0), program(1)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD BE46-06C0-6F24-6775
TEST(WritePlan, AWantedBlankSectorIsOnlyErased)
{
    const Bytes current = programmed(storage_test::kSectorBytes);
    EXPECT_EQ(planFor(current, erased(current.size())), Plan{erase(0)});
}

// uses-cert: stamp GOLD 2D56-B687-E3CE-9658
TEST(WritePlan, ASectorThatIsRightIsNotTouched)
{
    const Bytes current = programmed(storage_test::kTwoSectorsBytes);
    Bytes wanted = current;
    wanted[storage_test::kSecondSectorByte] = storage_test::kMoreBits;
    const Plan expected{erase(1), program(storage_test::kThirdPage),
                        program(storage_test::kFourthPage)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD 6EA4-E283-4CE2-4CF7
TEST(WritePlan, OperationsAreOrderedByAddress)
{
    const Bytes current = programmed(storage_test::kTwoSectorsBytes);
    Bytes wanted = current;
    wanted[0] = storage_test::kLessBits;
    wanted[storage_test::kFourthPageByte] = storage_test::kLessBits;
    const Plan expected{program(0), program(storage_test::kFourthPage)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD 5E2B-8639-1BFD-2291
TEST(WritePlan, APartialLastSectorStaysWithinTheData)
{
    const Bytes current = programmed(storage_test::kPartialBytes);
    Bytes wanted = current;
    wanted.back() = storage_test::kMoreBits;
    const Plan expected{erase(1), program(storage_test::kThirdPage),
                        program(storage_test::kFourthPage)};
    EXPECT_EQ(planFor(current, wanted), expected);
}

// uses-cert: stamp GOLD 279E-D178-1502-BC4A
TEST(WritePlan, APartialLastPageIsProgrammedWhenItDiffers)
{
    const Bytes current = erased(storage_test::kPartialBytes);
    Bytes wanted = current;
    wanted.back() = storage_test::kData;
    EXPECT_EQ(planFor(current, wanted),
              Plan{program(storage_test::kFourthPage)});
}

// uses-cert: stamp GOLD 4F09-C190-C793-D494
TEST(WritePlan, DifferentSizesAreRefused)
{
    const Bytes current = erased(storage_test::kSectorBytes);
    const Bytes wanted = erased(storage_test::kTwoSectorsBytes);
    expectRefused({current, wanted, kSmall});
}

// uses-cert: stamp GOLD 8DAD-735D-FC73-D023
TEST(WritePlan, AZeroSectorSizeIsRefused)
{
    const Bytes data = erased(storage_test::kSectorBytes);
    expectRefused({data, data, {0, storage_test::kPageBytes}});
}

// uses-cert: stamp GOLD 9977-09E1-99DC-E9E8
TEST(WritePlan, AZeroPageSizeIsRefused)
{
    const Bytes data = erased(storage_test::kSectorBytes);
    expectRefused({data, data, {storage_test::kSectorBytes, 0}});
}

// uses-cert: stamp GOLD 59E0-A376-A069-1AC4
TEST(WritePlan, APageSizeThatDoesNotDivideTheSectorIsRefused)
{
    const Bytes data = erased(storage_test::kSectorBytes);
    expectRefused({data, data,
                   {storage_test::kSectorBytes,
                    storage_test::kUnevenPageBytes}});
}

// uses-cert: stamp GOLD 42D9-A98E-0B49-F6BD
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
