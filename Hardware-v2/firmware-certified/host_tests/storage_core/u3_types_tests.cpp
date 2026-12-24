// uses-cert: stamp-file GOLD 6ED5-0E31-D92F-44C2
/// @file
/// Host tests of the U3 addresses, the U3 commands and the content limit.

#include <gtest/gtest.h>

#include <cstdint>

#include "storage/content_limit.hpp"
#include "storage/u3_address.hpp"
#include "storage/u3_command.hpp"
#include "u3_types_test_constants.hpp"

namespace {

using core::FlashOffset;
using Bytes = core::Size<core::bytes>;
using namespace storage;
using namespace storage_test;

/// The offset of a count of bytes from the start of U3.
// uses-cert: stamp GOLD 2727-AD73-F19E-81FE
FlashOffset at(std::int64_t count)
{
    return FlashOffset{Bytes{count}};
}

static_assert(!std::is_constructible_v<U3Address, FlashOffset>);
static_assert(!std::is_constructible_v<PageAddress, FlashOffset>);
static_assert(!std::is_constructible_v<SectorAddress, FlashOffset>);
static_assert(commandsAreSafe());
static_assert(opcodeOf(U3Command::SectorErase) == kOpSectorErase);
static_assert(opcodeOf(U3Command::PageProgram) == kOpPageProgram);

// uses-cert: stamp GOLD 5838-BE7A-B6C7-EC56
TEST(U3Address, ExistsOnlyInsideTheRegion)
{
    EXPECT_TRUE(U3Address::make(at(0)));
    EXPECT_TRUE(U3Address::make(at(kLastByte)));
    EXPECT_FALSE(U3Address::make(at(kPastEnd)));
}

// uses-cert: stamp GOLD 0040-E4C1-256F-F307
TEST(U3Address, HoldsOnlyWhatFitsBeforeTheEnd)
{
    const auto last = U3Address::make(at(kLastByte)).value();
    EXPECT_TRUE(last.holds(Bytes{1}));
    EXPECT_FALSE(last.holds(Bytes{2}));
}

// uses-cert: stamp GOLD 0611-7672-29EB-5D39
TEST(PageAddress, NeedsAPageBoundary)
{
    EXPECT_TRUE(PageAddress::make(at(kPageStart)));
    EXPECT_FALSE(PageAddress::make(at(kOddAddress)));
    EXPECT_FALSE(PageAddress::make(at(kPastEnd)));
}

// uses-cert: stamp GOLD 9E4D-DAB8-E459-D9E2
TEST(SectorAddress, NeedsASectorBoundary)
{
    EXPECT_TRUE(SectorAddress::make(at(kSectorStart)));
    EXPECT_FALSE(SectorAddress::make(at(kPageStart)));
    EXPECT_EQ(SectorAddress::make(at(kSectorStart))->address().offset(),
              at(kSectorStart));
}

// uses-cert: stamp GOLD 892D-196D-B66B-081E
TEST(U3Command, NoneIsForbidden)
{
    for (const U3Command command : kU3Commands) {
        EXPECT_FALSE(std::ranges::contains(kForbiddenU3Opcodes,
                                           opcodeOf(command)));
    }
}

// uses-cert: stamp GOLD E8C4-C346-8AD7-87A6
TEST(ContentLimit, IsDeclaredByItsUser)
{
    EXPECT_FALSE(ContentLimit::make(Bytes{0}));
    EXPECT_FALSE(ContentLimit::make(Bytes{kBeyondU3Bytes}));
    const auto limit = ContentLimit::make(Bytes{kSi4684Bytes}).value();
    EXPECT_TRUE(limit.admits(Bytes{kSi4684Bytes}));
    EXPECT_FALSE(limit.admits(Bytes{kLargerBytes}));
    EXPECT_FALSE(limit.admits(Bytes{0}));
}

}  // namespace
