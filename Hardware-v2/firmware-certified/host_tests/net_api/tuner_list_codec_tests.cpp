// uses-cert: stamp-file GOLD B7CC-1C4B-645B-CADE
/// @file
/// Contract tests of the service list and of the seek answer.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "api/json_reader.hpp"
#include "api/tuner_codec.hpp"
#include "api_test_constants.hpp"

namespace {

/// The list of the legacy test, with a label that ends with a NUL.
// uses-cert: stamp GOLD 4B60-6012-8F24-58CF
std::vector<api::DabServiceView> services()
{
    return {{api_test::kListedService, api_test::kListedComponent,
             std::string("RAI\0", sizeof("RAI"))}};
}

// uses-cert: stamp GOLD 7832-438A-A25B-1B49
TEST(ServicesCodec, WritesTheLegacyBody)
{
    EXPECT_EQ(api::serializeServices(services()),
              R"({"services":[{"service_id":1,"component_id":2,)"
              R"("label":"RAI"}]})");
}

// uses-cert: stamp GOLD 6019-AC53-AA25-222E
TEST(ServicesCodec, WritesAnEmptyList)
{
    EXPECT_EQ(api::serializeServices({}), R"({"services":[]})");
}

// uses-cert: stamp GOLD 32EC-12B5-9EAC-61C0
TEST(ServicesCodec, HasEveryMemberTheAppRequires)
{
    const std::string body = api::serializeServices(services());
    const auto object = api::JsonReader::parse(body);
    ASSERT_TRUE(object.has_value());
    const auto list = object->array("services");
    ASSERT_TRUE(list.has_value());
    const auto first = list->object(0);
    ASSERT_TRUE(first.has_value());
    EXPECT_TRUE(first->integer("service_id").has_value());
    EXPECT_TRUE(first->integer("component_id").has_value());
    EXPECT_TRUE(first->text("label").has_value());
}

// uses-cert: stamp GOLD 4EE2-6B6B-C4DD-8E0E
TEST(SeekResultCodec, WritesTheLegacyBody)
{
    EXPECT_EQ(api::serializeSeekResult(
        core::Frequency<core::kHz>{api_test::kFmKhz}),
              R"({"frequency_khz":101500})");
}

// uses-cert: stamp GOLD B7A1-5893-AA1A-B63C
TEST(SeekResultCodec, HasTheFrequencyAsAWholeNumber)
{
    const std::string body = api::serializeSeekResult(
        core::Frequency<core::kHz>{api_test::kFmKhz});
    const auto object = api::JsonReader::parse(body);
    ASSERT_TRUE(object.has_value());
    EXPECT_TRUE(object->integer("frequency_khz").has_value());
}

}  // namespace
