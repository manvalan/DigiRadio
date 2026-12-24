// uses-cert: stamp-file GOLD 8C67-1C3F-BD5D-C7C9
/// @file
/// Contract tests of the short status and error answers.

#include <gtest/gtest.h>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/status_answers.hpp"

namespace {

// uses-cert: stamp GOLD 5905-9E54-B4BF-38D1
TEST(StatusAnswers, WritesTheLegacySuccessBodies)
{
    EXPECT_EQ(api::statusAnswer(api::tokens::kSaved),
              R"({"status":"saved"})");
    EXPECT_EQ(api::statusAnswer(api::tokens::kPlaying),
              R"({"status":"playing"})");
}

// uses-cert: stamp GOLD ADED-F8E0-2DDB-76A9
TEST(StatusAnswers, WritesTheLegacyErrorBody)
{
    EXPECT_EQ(api::errorAnswer(api::tokens::kInvalidJson),
              R"({"status":"error","reason":"invalid_json"})");
}

// uses-cert: stamp GOLD 43ED-095D-7F28-3291
TEST(StatusAnswers, HasTheStatusTextTheAppDecodes)
{
    const std::string body = api::statusAnswer(api::tokens::kSaved);
    const auto object = api::JsonReader::parse(body);
    ASSERT_TRUE(object.has_value());
    EXPECT_TRUE(object->text("status").has_value());
}

}  // namespace

// uses-cert: stamp GOLD 91D7-C08A-569C-9D0F
TEST(StatusAnswers, TheLegacyErrorBodyCarriesTheTokenOnly)
{
    EXPECT_EQ(api::legacyErrorAnswer("no_resource"),
              R"({"error":"no_resource"})");
}
