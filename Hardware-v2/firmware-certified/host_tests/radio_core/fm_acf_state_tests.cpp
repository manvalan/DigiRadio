// uses-cert: stamp-file GOLD DCB0-4099-9C78-8EBF
/// @file
/// Host tests of FM_ACF_STATUS: the command and the reading of its reply.

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>

#include <gtest/gtest.h>

#include "fm_acf_state_test_constants.hpp"
#include "radio/fm_acf_state.hpp"
#include "radio/fm_command.hpp"

namespace {

using radio::AcfActivity;
using radio::AcfConvergence;

/// FM_ACF_STATUS reading of the raw bytes of one reply.
// uses-cert: stamp GOLD 0B13-B4FF-CE4D-C68C
radio::RadioResult<radio::FmAcfState> read(
    std::span<const std::uint8_t> raw)
{
    const auto reply = radio::SiReply::parse(raw);
    if (!reply) {
        return std::unexpected(reply.error());
    }
    return radio::parseFmAcf(*reply);
}

/// The error of reading raw, empty when it reads.
// uses-cert: stamp GOLD 1416-E2E8-4C28-6CDC
std::optional<radio::RadioError> errorOf(std::span<const std::uint8_t> raw)
{
    const auto state = read(raw);
    if (state) {
        return std::nullopt;
    }
    return state.error();
}

/// A function in the given activity and convergence.
// uses-cert: stamp GOLD 3410-1D6A-0DFE-6B4D
radio::AcfFunctionState function(AcfActivity activity,
                                 AcfConvergence convergence)
{
    return {.activity = activity, .convergence = convergence};
}

}  // namespace

/// Opcode 0x33 and an ARG1 without ACFACK.
// uses-cert: stamp GOLD 8A21-F98B-40A3-F813
TEST(FmAcfState, CommandLeavesTheInterrupts)
{
    EXPECT_TRUE(std::ranges::equal(radio::fmAcfStatus().bytes(),
                                   radio_test::kAcfStatusBytes));
}

/// Every function active and moving, the values with their units.
// uses-cert: stamp GOLD 032A-8B52-8FF9-4AA0
TEST(FmAcfState, ReadsActiveFunctions)
{
    const auto state = read(radio_test::kAcfActiveReply);
    ASSERT_TRUE(state.has_value());
    const auto moving = function(AcfActivity::Active,
                                 AcfConvergence::Settling);
    EXPECT_EQ(state->blend, moving);
    EXPECT_EQ(state->highCut, moving);
    EXPECT_EQ(state->softMute, moving);
    EXPECT_EQ(state->attenuation.value(), radio_test::kActiveAttenuationDb);
    EXPECT_EQ(state->highCutFrequency.value(),
              radio_test::kActiveHighCutHz);
    EXPECT_EQ(state->pilot, radio::StereoPilot::Present);
    EXPECT_EQ(state->separation.value(), radio_test::kActiveSeparationPct);
}

/// Every function idle and settled; the reserved bits of RESP6 are not
/// part of ATTN.
// uses-cert: stamp GOLD E91C-B9ED-244E-7674
TEST(FmAcfState, ReadsIdleFunctions)
{
    const auto state = read(radio_test::kAcfIdleReply);
    ASSERT_TRUE(state.has_value());
    const auto still = function(AcfActivity::Idle, AcfConvergence::Settled);
    EXPECT_EQ(state->blend, still);
    EXPECT_EQ(state->highCut, still);
    EXPECT_EQ(state->softMute, still);
    EXPECT_EQ(state->attenuation.value(), 0);
    EXPECT_EQ(state->highCutFrequency.value(), radio_test::kIdleHighCutHz);
    EXPECT_EQ(state->separation.value(), radio_test::kFullSeparationPct);
}

/// Each CONV and STATE bit belongs to its own function.
// uses-cert: stamp GOLD 7B50-7526-81BD-85A6
TEST(FmAcfState, EachBitHasItsFunction)
{
    const auto first = read(radio_test::kAcfBlendSettledReply);
    const auto second = read(radio_test::kAcfMuteActiveReply);
    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());
    EXPECT_EQ(first->blend,
              function(AcfActivity::Idle, AcfConvergence::Settled));
    EXPECT_EQ(first->highCut,
              function(AcfActivity::Active, AcfConvergence::Settling));
    EXPECT_EQ(first->softMute,
              function(AcfActivity::Idle, AcfConvergence::Settling));
    EXPECT_EQ(second->blend,
              function(AcfActivity::Idle, AcfConvergence::Settling));
    EXPECT_EQ(second->highCut,
              function(AcfActivity::Idle, AcfConvergence::Settled));
    EXPECT_EQ(second->softMute,
              function(AcfActivity::Active, AcfConvergence::Settled));
}

/// HIGHCUT_CONV and SMUTE_CONV, each alone, settle only their function.
// uses-cert: stamp GOLD F74C-CE23-D41A-2A6B
TEST(FmAcfState, EachConvergenceBitAlone)
{
    const auto highCut = read(radio_test::kAcfHighCutConvReply);
    const auto softMute = read(radio_test::kAcfMuteConvReply);
    ASSERT_TRUE(highCut.has_value());
    ASSERT_TRUE(softMute.has_value());
    EXPECT_EQ(highCut->highCut,
              function(AcfActivity::Idle, AcfConvergence::Settled));
    EXPECT_EQ(highCut->softMute,
              function(AcfActivity::Idle, AcfConvergence::Settling));
    EXPECT_EQ(softMute->highCut,
              function(AcfActivity::Idle, AcfConvergence::Settling));
    EXPECT_EQ(softMute->softMute,
              function(AcfActivity::Idle, AcfConvergence::Settled));
}

/// Without the pilot the separation is still read as the chip says it.
// uses-cert: stamp GOLD DE85-824F-E914-F04A
TEST(FmAcfState, ReadsAMissingPilot)
{
    const auto state = read(radio_test::kAcfNoPilotReply);
    ASSERT_TRUE(state.has_value());
    EXPECT_EQ(state->pilot, radio::StereoPilot::Absent);
    EXPECT_EQ(state->separation.value(), radio_test::kFullSeparationPct);
    EXPECT_EQ(state->attenuation.value(), radio_test::kEdgeAttenuationDb);
    EXPECT_EQ(state->highCutFrequency.value(), radio_test::kEdgeHighCutHz);
}

/// The pilot with no separation at all is a valid reading.
// uses-cert: stamp GOLD 2B49-FF0D-72C7-1360
TEST(FmAcfState, ReadsTheLowestSeparation)
{
    const auto state = read(radio_test::kAcfMonoPilotReply);
    ASSERT_TRUE(state.has_value());
    EXPECT_EQ(state->pilot, radio::StereoPilot::Present);
    EXPECT_EQ(state->separation.value(), 0);
}

/// Values outside the ranges of AN649 are a bad reply.
// uses-cert: stamp GOLD 2BDD-734B-98C7-0054
TEST(FmAcfState, OutOfRangeValuesAreBad)
{
    EXPECT_EQ(errorOf(radio_test::kAcfCutTooLowReply),
              radio::RadioError::BadReply);
    EXPECT_EQ(errorOf(radio_test::kAcfCutTooHighReply),
              radio::RadioError::BadReply);
    EXPECT_EQ(errorOf(radio_test::kAcfOverSeparationReply),
              radio::RadioError::BadReply);
}

/// A reply that ends before STBLEND is a bad reply.
// uses-cert: stamp GOLD 6C55-9132-0022-19F7
TEST(FmAcfState, ShortReplyIsBad)
{
    EXPECT_EQ(errorOf(radio_test::kAcfShortReply),
              radio::RadioError::BadReply);
}

/// The status decides before the payload.
// uses-cert: stamp GOLD 8507-DB93-2F92-A02B
TEST(FmAcfState, StatusErrorsComeFirst)
{
    EXPECT_EQ(errorOf(radio_test::kAcfBusyReply),
              radio::RadioError::NotReady);
    EXPECT_EQ(errorOf(radio_test::kAcfRefusedReply),
              radio::RadioError::CommandRejected);
}
