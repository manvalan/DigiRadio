// uses-cert: stamp-file GOLD 025F-3BFB-3B14-D9B1
/// @file
/// Contract tests of the short status and error answers.

#include <gtest/gtest.h>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/status_answers.hpp"

namespace {

// uses-cert: stamp GOLD 4B98-6D5B-D614-1CA4
TEST(StatusAnswers, WritesTheLegacySuccessBodies)
{
    EXPECT_EQ(api::statusAnswer(api::tokens::kSaved),
              R"({"status":"saved"})");
    EXPECT_EQ(api::statusAnswer(api::tokens::kPlaying),
              R"({"status":"playing"})");
}

// uses-cert: stamp GOLD E540-A209-1A6D-3941
TEST(StatusAnswers, WritesTheLegacyErrorBody)
{
    EXPECT_EQ(api::errorAnswer(api::tokens::kInvalidJson),
              R"({"status":"error","reason":"invalid_json"})");
}

// uses-cert: stamp GOLD 335C-13E1-C360-6F76
TEST(StatusAnswers, HasTheStatusTextTheAppDecodes)
{
    const std::string body = api::statusAnswer(api::tokens::kSaved);
    const auto object = api::JsonReader::parse(body);
    ASSERT_TRUE(object.has_value());
    EXPECT_TRUE(object->text("status").has_value());
}

}  // namespace

// uses-cert: stamp GOLD D274-2C2B-E02F-D5DF
TEST(StatusAnswers, TheLegacyErrorBodyCarriesTheTokenOnly)
{
    EXPECT_EQ(api::legacyErrorAnswer("no_resource"),
              R"({"error":"no_resource"})");
}
