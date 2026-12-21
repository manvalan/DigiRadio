// uses-cert: stamp-file GOLD 226E-1AF9-B6F5-7B2E
/// @file
/// Host tests of the bytes of the DAB commands.

#include <algorithm>

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_command.hpp"

namespace {

using radio::DabChannel;

// uses-cert: stamp GOLD 31C2-0415-51F5-B829
TEST(DabCommand, tunesAChannelByItsIndex)
{
    const auto channel = DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(channel.has_value());
    EXPECT_TRUE(std::ranges::equal(radio::dabTuneFreq(*channel).bytes(),
                                   radio_test::kTuneLastBytes));
}

}  // namespace
