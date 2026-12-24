// uses-cert: stamp-file GOLD 707F-B5D7-D240-715C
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
// uses-cert: stamp GOLD 17ED-0968-72FC-FD7F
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

// uses-cert: stamp GOLD D2A6-A30F-F6BB-0767
TEST(U3Address, ExistsOnlyInsideTheRegion)
{
    EXPECT_TRUE(U3Address::make(at(0)));
    EXPECT_TRUE(U3Address::make(at(kLastByte)));
    EXPECT_FALSE(U3Address::make(at(kPastEnd)));
}

// uses-cert: stamp GOLD 3C64-2F70-88B4-7D98
TEST(U3Address, HoldsOnlyWhatFitsBeforeTheEnd)
{
    const auto last = U3Address::make(at(kLastByte)).value();
    EXPECT_TRUE(last.holds(Bytes{1}));
    EXPECT_FALSE(last.holds(Bytes{2}));
}

// uses-cert: stamp GOLD 6785-E124-345C-C008
TEST(PageAddress, NeedsAPageBoundary)
{
    EXPECT_TRUE(PageAddress::make(at(kPageStart)));
    EXPECT_FALSE(PageAddress::make(at(kOddAddress)));
    EXPECT_FALSE(PageAddress::make(at(kPastEnd)));
}

// uses-cert: stamp GOLD A6DE-7EDD-6A3F-87EA
TEST(SectorAddress, NeedsASectorBoundary)
{
    EXPECT_TRUE(SectorAddress::make(at(kSectorStart)));
    EXPECT_FALSE(SectorAddress::make(at(kPageStart)));
    EXPECT_EQ(SectorAddress::make(at(kSectorStart))->address().offset(),
              at(kSectorStart));
}

// uses-cert: stamp GOLD 2888-3FDD-A758-E123
TEST(U3Command, NoneIsForbidden)
{
    for (const U3Command command : kU3Commands) {
        EXPECT_FALSE(std::ranges::contains(kForbiddenU3Opcodes,
                                           opcodeOf(command)));
    }
}

// uses-cert: stamp GOLD 07AB-444E-B3A3-9BAB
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
