// uses-cert: stamp-file GOLD 4564-2900-2FEF-6B54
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

// uses-cert: stamp GOLD 4382-9720-F43A-ACDF
void expectBadReply(std::span<const std::uint8_t> payload)
{
    const auto list = radio::parseServiceList(payload);
    ASSERT_FALSE(list.has_value());
    EXPECT_EQ(list.error(), radio::RadioError::BadReply);
}

// uses-cert: stamp GOLD 97AA-1B94-D68E-27EE
TEST(DabServiceList, acceptsAListWithoutServices)
{
    const auto list = radio::parseServiceList(radio_test::kEmptyList);
    ASSERT_TRUE(list.has_value());
    EXPECT_TRUE(list->services().empty());
}

// uses-cert: stamp GOLD C46B-E98D-826C-3F55
TEST(DabServiceList, refusesASizeThatDoesNotMatchTheBytes)
{
    expectBadReply(radio_test::kCutHeader);
    expectBadReply(radio_test::kSizeAboveBytes);
    expectBadReply(radio_test::kSizeBelowHeader);
}

// uses-cert: stamp GOLD D834-04FA-B78E-145D
TEST(DabServiceList, refusesAListLongerThanTheLimit)
{
    std::vector<std::uint8_t> payload(radio_test::kTooLongListBytes);
    std::ranges::copy(radio_test::kTooLongListHeader, payload.begin());
    expectBadReply(payload);
}

// uses-cert: stamp GOLD 55EF-34AF-AD84-C945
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

// uses-cert: stamp GOLD 7808-F9AE-ED7F-D357
TEST(DabServiceList, refusesACutList)
{
    expectBadReply(radio_test::kCutRecord);
    expectBadReply(radio_test::kCutComponents);
}

// uses-cert: stamp GOLD 9396-8F2B-2705-0A9C
TEST(DabServiceList, takesUpToTheMostServices)
{
    std::vector<std::uint8_t> payload(radio_test::kMostServicesBytes);
    std::ranges::copy(radio_test::kMostServicesHeader, payload.begin());
    const auto list = radio::parseServiceList(payload);
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->services().size(), radio_test::kMostServices);
}

// uses-cert: stamp GOLD B5D1-3808-99C3-61C4
TEST(DabServiceList, refusesMoreServicesThanTheLimit)
{
    std::vector<std::uint8_t> payload(radio_test::kTooManyServicesBytes);
    std::ranges::copy(radio_test::kTooManyServicesHeader, payload.begin());
    expectBadReply(payload);
}

// uses-cert: stamp GOLD 1A27-02CC-B421-8495
TEST(DabServiceList, trimsTheLabels)
{
    const auto list = radio::parseServiceList(radio_test::kTwoServices);
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->services().front().name(), radio_test::kFirstLabel);
    EXPECT_EQ(list->services().back().name(), radio_test::kSecondLabel);
}

}  // namespace
