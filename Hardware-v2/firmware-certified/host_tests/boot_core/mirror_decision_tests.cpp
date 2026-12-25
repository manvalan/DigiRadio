// uses-cert: stamp-file GOLD 1DF6-711C-FCF1-175C
/// @file
/// Every combination of the rule of the copy.
#include <gtest/gtest.h>

#include <array>

#include "boot/mirror_decision.hpp"

namespace {

using boot::LinkProven;
using boot::MirrorDecision;
using boot::ProductionNewer;
using boot::SafeCopyState;

constexpr auto kHeld = std::to_array<SafeCopyState>(
    {SafeCopyState::Missing, SafeCopyState::Same, SafeCopyState::Different});
constexpr auto kNewer = std::to_array<ProductionNewer>(
    {ProductionNewer::No, ProductionNewer::Yes});

}  // namespace

// uses-cert: stamp GOLD 47A1-3D19-5DC7-8CE6
TEST(MirrorDecisionTest, AnUnprovenLinkNeverCopies)
{
    for (const auto held : kHeld) {
        for (const auto newer : kNewer) {
            EXPECT_FALSE(
                MirrorDecision::shouldCopy(held, newer, LinkProven::No));
        }
    }
}

// uses-cert: stamp GOLD 97CB-C1F7-082C-02B3
TEST(MirrorDecisionTest, AMissingNetworkIsCopiedWhateverTheMark)
{
    for (const auto newer : kNewer) {
        EXPECT_TRUE(MirrorDecision::shouldCopy(SafeCopyState::Missing, newer,
                                               LinkProven::Yes));
    }
}

// uses-cert: stamp GOLD 7803-51B7-1055-B637
TEST(MirrorDecisionTest, TheSameNetworkIsNeverCopied)
{
    for (const auto newer : kNewer) {
        EXPECT_FALSE(MirrorDecision::shouldCopy(SafeCopyState::Same, newer,
                                                LinkProven::Yes));
    }
}

// uses-cert: stamp GOLD C657-768B-7F1B-6E54
TEST(MirrorDecisionTest, AnotherNetworkIsCopiedOnlyWithTheMark)
{
    EXPECT_FALSE(MirrorDecision::shouldCopy(
        SafeCopyState::Different, ProductionNewer::No, LinkProven::Yes));
    EXPECT_TRUE(MirrorDecision::shouldCopy(
        SafeCopyState::Different, ProductionNewer::Yes, LinkProven::Yes));
}
