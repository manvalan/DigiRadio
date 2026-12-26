// uses-cert: stamp-file GOLD 87FC-64F7-9687-9B6C
/// @file
/// Every combination of the rule of the copy.
#include <gtest/gtest.h>

#include <array>

#include "boot/mirror_decision.hpp"

namespace {

using boot::JoinedProduction;
using boot::LinkProven;
using boot::MirrorDecision;
using boot::ProductionNewer;
using boot::SafeCopyState;

constexpr auto kHeld = std::to_array<SafeCopyState>(
    {SafeCopyState::Missing, SafeCopyState::Same, SafeCopyState::Different});
constexpr auto kNewer = std::to_array<ProductionNewer>(
    {ProductionNewer::No, ProductionNewer::Yes});
constexpr auto kJoined = std::to_array<JoinedProduction>(
    {JoinedProduction::No, JoinedProduction::Yes});
constexpr auto kLink =
    std::to_array<LinkProven>({LinkProven::No, LinkProven::Yes});

/// Every case but the one that clears must answer no.
// uses-cert: stamp GOLD 5483-3577-C12A-6E1D
void expectClearsOnlyFor(SafeCopyState held, ProductionNewer newer)
{
    for (const auto joined : kJoined) {
        for (const auto link : kLink) {
            const bool expected =
                held == SafeCopyState::Same &&
                newer == ProductionNewer::Yes &&
                joined == JoinedProduction::Yes && link == LinkProven::Yes;
            EXPECT_EQ(
                MirrorDecision::clearsMark(held, newer, joined, link),
                expected);
        }
    }
}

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

// uses-cert: stamp GOLD D81C-9AA7-AFDC-CC14
TEST(MirrorDecisionTest, TheMarkIsClearedOnlyForTheHeldProductionNetwork)
{
    for (const auto held : kHeld) {
        for (const auto newer : kNewer) {
            expectClearsOnlyFor(held, newer);
        }
    }
}
