// uses-cert: stamp-file GOLD B015-603C-0F49-F6BD
/// @file
/// The sound starts at a quarter of the ring or after three seconds.

#include <gtest/gtest.h>

#include "stream/start_gate.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::RingBytes;
using stream::StartGate;
using stream::StartVerdict;
using namespace stream_test;

// uses-cert: stamp GOLD A9B2-FB9E-D4A1-541B
StartVerdict verdictAt(core::Size<core::bytes> level,
                       core::Delay<core::ms> elapsed)
{
    const StartGate gate(kOpened);
    return gate.verdict(RingBytes::make(level, kFullRing).value(),
                        kOpened + elapsed);
}

// uses-cert: stamp GOLD 3E2B-605E-A90C-71A6
TEST(StartGate, StartsAtOnceFromAQuarterOfTheRing)
{
    EXPECT_EQ(verdictAt(kBelowQuarter, kNoTime), StartVerdict::Wait);
    EXPECT_EQ(verdictAt(kQuarter, kNoTime), StartVerdict::Start);
    EXPECT_EQ(verdictAt(kAboveQuarter, kNoTime), StartVerdict::Start);
}

// uses-cert: stamp GOLD 46B4-3AF8-02DD-9E1B
TEST(StartGate, StartsWithOneBlockAfterThreeSeconds)
{
    EXPECT_EQ(verdictAt(kBlock, kBeforeStartTimeout), StartVerdict::Wait);
    EXPECT_EQ(verdictAt(kBlock, kAtStartTimeout), StartVerdict::Start);
    EXPECT_EQ(verdictAt(kBlock, kAfterStartTimeout), StartVerdict::Start);
}

// uses-cert: stamp GOLD 21A7-CAF8-A5C7-1C50
TEST(StartGate, NeverStartsAfterThreeSecondsWithoutAWholeBlock)
{
    EXPECT_EQ(verdictAt(kBelowBlock, kAfterStartTimeout), StartVerdict::Wait);
    EXPECT_EQ(verdictAt(kEmptyRing, kAfterStartTimeout), StartVerdict::Wait);
}

// uses-cert: stamp GOLD 3068-E08D-FC22-C917
TEST(StartGate, ARingWithoutMemoryNeverStarts)
{
    const StartGate gate(kOpened);
    const auto none = RingBytes::make(kEmptyRing, kEmptyRing).value();
    EXPECT_EQ(gate.verdict(none, kOpened + kAfterStartTimeout),
              StartVerdict::Wait);
}

}  // namespace
