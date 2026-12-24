// uses-cert: stamp-file GOLD 045B-1D15-B59F-D704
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
// uses-cert: stamp GOLD E37F-58BC-8C7B-910B
std::vector<api::DabServiceView> services()
{
    return {{api_test::kListedService, api_test::kListedComponent,
             std::string("RAI\0", sizeof("RAI"))}};
}

// uses-cert: stamp GOLD 8A22-ED6E-5034-3BB1
TEST(ServicesCodec, WritesTheLegacyBody)
{
    EXPECT_EQ(api::serializeServices(services()),
              R"({"services":[{"service_id":1,"component_id":2,)"
              R"("label":"RAI"}]})");
}

// uses-cert: stamp GOLD 89EE-8493-1067-DBC5
TEST(ServicesCodec, WritesAnEmptyList)
{
    EXPECT_EQ(api::serializeServices({}), R"({"services":[]})");
}

// uses-cert: stamp GOLD 38DE-CB5C-7269-6FE7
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

// uses-cert: stamp GOLD 52D0-CE46-90AC-6512
TEST(SeekResultCodec, WritesTheLegacyBody)
{
    EXPECT_EQ(api::serializeSeekResult(
        core::Frequency<core::kHz>{api_test::kFmKhz}),
              R"({"frequency_khz":101500})");
}

// uses-cert: stamp GOLD ACEE-26BD-D51D-AB4F
TEST(SeekResultCodec, HasTheFrequencyAsAWholeNumber)
{
    const std::string body = api::serializeSeekResult(
        core::Frequency<core::kHz>{api_test::kFmKhz});
    const auto object = api::JsonReader::parse(body);
    ASSERT_TRUE(object.has_value());
    EXPECT_TRUE(object->integer("frequency_khz").has_value());
}

}  // namespace
