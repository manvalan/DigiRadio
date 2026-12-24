// uses-cert: stamp-file GOLD 37C7-11EE-3523-8A02
/// @file
/// Host test: the FM and DAB commands share one STC acknowledge type.

#include <algorithm>

#include <gtest/gtest.h>

#include "radio/dab_command.hpp"
#include "radio/fm_command.hpp"

/// Both command headers live in one translation unit.
// uses-cert: stamp GOLD 98BA-E14D-1EDA-9C7A
TEST(StcAck, ClearAndAcknowledgeAreTheSameRequest)
{
    EXPECT_EQ(radio::StcAck::Clear, radio::StcAck::Acknowledge);
    EXPECT_FALSE(std::ranges::equal(
        radio::fmRsqStatus(radio::StcAck::Clear).bytes(),
        radio::dabDigradStatus(radio::StcAck::Acknowledge).bytes()));
}
