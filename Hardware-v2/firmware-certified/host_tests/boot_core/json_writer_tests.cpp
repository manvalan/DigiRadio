// uses-cert: stamp-file GOLD 11ED-B029-2B95-B196
/// @file
/// Host tests of the quoting of JSON texts.

#include <string>

#include <gtest/gtest.h>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "core/json.hpp"
#include "json_writer_test_constants.hpp"

namespace {

/// True when the core recogniser accepts the text as one JSON value.
// uses-cert: stamp GOLD 44FF-F0FC-C517-A027
bool isJson(const std::string& text)
{
    constexpr core::json::Limits kLimits{
        core::Size<core::bytes>{boot_test::kWriterTextLimit},
        core::json::NestingDepth::fixed(boot_test::kWriterDepthLimit),
        core::json::MemberCount::fixed(boot_test::kWriterMemberLimit)};
    return core::json::recognize(text, kLimits).has_value();
}

/// The control characters are written as unicode escapes.
// uses-cert: stamp GOLD 63FC-11FE-E736-0BDC
TEST(QuoteJsonTextTest, EscapesTheControlCharacters)
{
    EXPECT_EQ(boot::quoteJsonText(boot_test::kNulText), boot_test::kQuotedNul);
    EXPECT_EQ(boot::quoteJsonText(boot_test::kLineFeedText),
              boot_test::kQuotedLineFeed);
    EXPECT_EQ(boot::quoteJsonText(boot_test::kLastControlText),
              boot_test::kQuotedLastControl);
}

/// The quote and the backslash keep their short escapes.
// uses-cert: stamp GOLD 079E-AFD0-CB66-E3D0
TEST(QuoteJsonTextTest, KeepsTheEscapesOfQuoteAndBackslash)
{
    EXPECT_EQ(boot::quoteJsonText("\""), boot_test::kQuotedQuote);
    EXPECT_EQ(boot::quoteJsonText("\\"), boot_test::kQuotedBackslash);
}

/// Ordinary text, UTF-8 included, is not changed.
// uses-cert: stamp GOLD D117-2880-67BF-006A
TEST(QuoteJsonTextTest, LeavesPlainTextUnchanged)
{
    EXPECT_EQ(boot::quoteJsonText(boot_test::kPlainText),
              boot_test::kQuotedPlainText);
}

/// Every control character gives a text the JSON recogniser accepts.
// uses-cert: stamp GOLD 34F6-3DE6-3F50-0368
TEST(QuoteJsonTextTest, GivesValidJsonForEveryControlCharacter)
{
    for (char symbol = 0; symbol < ' '; ++symbol) {
        const std::string quoted =
            boot::quoteJsonText(std::string(1, symbol));

        EXPECT_TRUE(isJson(quoted)) << quoted;
    }
}

/// A null character written as an escape is valid JSON (RFC 8259).
// uses-cert: stamp GOLD 8F5E-0A1A-152C-C7B8
TEST(QuoteJsonTextTest, WritesANullCharacterTheCoreRecogniserAccepts)
{
    EXPECT_TRUE(isJson(boot::quoteJsonText(boot_test::kNulText)));
}

/// A member with control characters keeps the whole object valid.
// uses-cert: stamp GOLD 5816-F589-EBC7-AECC
TEST(QuoteJsonTextTest, KeepsAnObjectValidJson)
{
    boot::JsonObjectBuilder object;
    object.addText(boot_test::kLineFeedText, boot_test::kLastControlText);

    EXPECT_TRUE(isJson(object.str())) << object.str();
}

}  // namespace
