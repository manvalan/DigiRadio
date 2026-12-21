// uses-cert: stamp-file GOLD 8412-5B65-3AEA-6BE7
/// @file
/// Host tests of the reading of GET_DIGITAL_SERVICE_LIST.

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_service_list.hpp"

namespace {

// uses-cert: stamp GOLD C7A2-9AEE-C8B6-82AF
void expectBadReply(std::span<const std::uint8_t> payload)
{
    const auto list = radio::parseServiceList(payload);
    ASSERT_FALSE(list.has_value());
    EXPECT_EQ(list.error(), radio::RadioError::BadReply);
}

// uses-cert: stamp GOLD 3CF7-137A-15FD-E594
TEST(DabServiceList, acceptsAListWithoutServices)
{
    const auto list = radio::parseServiceList(radio_test::kEmptyList);
    ASSERT_TRUE(list.has_value());
    EXPECT_TRUE(list->services().empty());
}

// uses-cert: stamp GOLD 2920-468B-FD2A-EAF5
TEST(DabServiceList, refusesASizeThatDoesNotMatchTheBytes)
{
    expectBadReply(radio_test::kCutHeader);
    expectBadReply(radio_test::kSizeAboveBytes);
    expectBadReply(radio_test::kSizeBelowHeader);
}

// uses-cert: stamp GOLD E340-E527-C1C6-E7BC
TEST(DabServiceList, refusesAListLongerThanTheLimit)
{
    std::vector<std::uint8_t> payload(radio_test::kTooLongListBytes);
    std::ranges::copy(radio_test::kTooLongListHeader, payload.begin());
    expectBadReply(payload);
}

}  // namespace
