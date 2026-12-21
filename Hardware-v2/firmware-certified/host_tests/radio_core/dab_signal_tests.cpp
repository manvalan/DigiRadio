// uses-cert: stamp-file GOLD 4F2E-6F54-DC75-9A19
/// @file
/// Host tests of the reading of DAB_DIGRAD_STATUS.

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_signal.hpp"

namespace {

// uses-cert: stamp GOLD DC6B-7A9C-7B13-390C
TEST(DabSignal, refusesAShortReply)
{
    const auto reply = radio::SiReply::parse(radio_test::kShortDigradReply);
    ASSERT_TRUE(reply.has_value());
    const auto signal = radio::parseDigradStatus(*reply);
    ASSERT_FALSE(signal.has_value());
    EXPECT_EQ(signal.error(), radio::RadioError::BadReply);
}

}  // namespace
