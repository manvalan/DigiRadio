// uses-cert: stamp-file GOLD 243C-11EA-A503-8163
/// @file
/// Host test: the FM and DAB commands share one STC acknowledge type.

#include <algorithm>

#include <gtest/gtest.h>

#include "radio/dab_command.hpp"
#include "radio/fm_command.hpp"

/// Both command headers live in one translation unit.
// uses-cert: stamp GOLD 0BD3-0773-A123-7F33
TEST(StcAck, ClearAndAcknowledgeAreTheSameRequest)
{
    EXPECT_EQ(radio::StcAck::Clear, radio::StcAck::Acknowledge);
    EXPECT_FALSE(std::ranges::equal(
        radio::fmRsqStatus(radio::StcAck::Clear).bytes(),
        radio::dabDigradStatus(radio::StcAck::Acknowledge).bytes()));
}
