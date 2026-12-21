// uses-cert: stamp-file GOLD 28EF-F493-BAA4-9D27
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

// uses-cert: stamp GOLD 7869-4E8C-A677-5ECD
TEST(DabServiceList, readsServicesAndTheirComponents)
{
    const auto list = radio::parseServiceList(radio_test::kTwoServices);
    ASSERT_TRUE(list.has_value());
    ASSERT_EQ(list->services().size(), 2);
    const radio::DabService& first = list->services().front();
    EXPECT_EQ(first.serviceId, radio_test::kFirstServiceId);
    EXPECT_EQ(first.type, radio_test::kFirstServiceType);
    ASSERT_EQ(first.componentCount, radio_test::kFirstComponents.size());
    EXPECT_TRUE(std::ranges::equal(
        std::span(first.componentIds).first(first.componentCount),
        radio_test::kFirstComponents));
    EXPECT_EQ(list->services().back().serviceId,
              radio_test::kSecondServiceId);
    EXPECT_EQ(list->services().back().componentCount, 0);
}

// uses-cert: stamp GOLD 11D0-FC93-B46C-00B1
TEST(DabServiceList, refusesACutList)
{
    expectBadReply(radio_test::kCutRecord);
    expectBadReply(radio_test::kCutComponents);
}

// uses-cert: stamp GOLD 59B0-D179-A055-026C
TEST(DabServiceList, takesUpToTheMostServices)
{
    std::vector<std::uint8_t> payload(radio_test::kMostServicesBytes);
    std::ranges::copy(radio_test::kMostServicesHeader, payload.begin());
    const auto list = radio::parseServiceList(payload);
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->services().size(), radio_test::kMostServices);
}

// uses-cert: stamp GOLD BB2E-0147-F800-115D
TEST(DabServiceList, refusesMoreServicesThanTheLimit)
{
    std::vector<std::uint8_t> payload(radio_test::kTooManyServicesBytes);
    std::ranges::copy(radio_test::kTooManyServicesHeader, payload.begin());
    expectBadReply(payload);
}

// uses-cert: stamp GOLD 3C9C-3C2C-9619-EC11
TEST(DabServiceList, trimsTheLabels)
{
    const auto list = radio::parseServiceList(radio_test::kTwoServices);
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->services().front().name(), radio_test::kFirstLabel);
    EXPECT_EQ(list->services().back().name(), radio_test::kSecondLabel);
}

}  // namespace
