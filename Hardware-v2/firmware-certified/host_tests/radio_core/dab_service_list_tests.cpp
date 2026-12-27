// uses-cert: stamp-file GOLD D8C8-CBF9-D264-D5E3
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

/// The list a payload holds, parsed into a list of the test.
// uses-cert: stamp GOLD 668B-7B46-D05A-6953
radio::RadioResult<radio::ServiceList> parse(
    std::span<const std::uint8_t> payload)
{
    radio::ServiceList list;
    return radio::parseServiceList(payload, list).transform(
        [&] { return list; });
}

// uses-cert: stamp GOLD 8C71-0EF7-7466-B5B8
void expectBadReply(std::span<const std::uint8_t> payload)
{
    const auto list = parse(payload);
    ASSERT_FALSE(list.has_value());
    EXPECT_EQ(list.error(), radio::RadioError::BadReply);
}

// uses-cert: stamp GOLD 39FF-9EE6-B1EB-EE08
TEST(DabServiceList, acceptsAListWithoutServices)
{
    const auto list = parse(radio_test::kEmptyList);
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

// uses-cert: stamp GOLD 61A6-6B04-C7F2-04E5
TEST(DabServiceList, readsServicesAndTheirComponents)
{
    const auto list = parse(radio_test::kTwoServices);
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

/// R6: P/D 0 in Info1 is a programme, whatever the programme type.
// uses-cert: stamp GOLD 9AA0-55AA-BE12-92E6
TEST(DabServiceList, readsAProgrammeFromTheFlag)
{
    const radio::DabService service{.type = radio_test::kProgrammeInfo};
    EXPECT_EQ(service.kind(), radio::DabServiceKind::Audio);
}

/// R6: P/D 1 in Info1 is a data service.
// uses-cert: stamp GOLD 322F-3181-8274-351D
TEST(DabServiceList, readsADataServiceFromTheFlag)
{
    const radio::DabService service{.type = radio_test::kDataInfo};
    EXPECT_EQ(service.kind(), radio::DabServiceKind::Data);
}

// uses-cert: stamp GOLD 7808-F9AE-ED7F-D357
TEST(DabServiceList, refusesACutList)
{
    expectBadReply(radio_test::kCutRecord);
    expectBadReply(radio_test::kCutComponents);
}

// uses-cert: stamp GOLD 27A1-1106-65AD-8775
TEST(DabServiceList, takesUpToTheMostServices)
{
    std::vector<std::uint8_t> payload(radio_test::kMostServicesBytes);
    std::ranges::copy(radio_test::kMostServicesHeader, payload.begin());
    const auto list = parse(payload);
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

// uses-cert: stamp GOLD E4E8-59C1-74AF-CBE9
TEST(DabServiceList, trimsTheLabels)
{
    const auto list = parse(radio_test::kTwoServices);
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->services().front().name(), radio_test::kFirstLabel);
    EXPECT_EQ(list->services().back().name(), radio_test::kSecondLabel);
}

}  // namespace
