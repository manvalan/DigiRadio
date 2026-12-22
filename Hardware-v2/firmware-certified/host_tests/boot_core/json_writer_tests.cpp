// uses-cert: stamp-file GOLD BD1A-364B-DFFB-76AF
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
// uses-cert: stamp GOLD C461-503F-7116-EA50
bool isJson(const std::string& text)
{
    constexpr core::json::Limits kLimits{
        core::Size<core::bytes>{boot_test::kWriterTextLimit},
        core::json::NestingDepth::fixed(boot_test::kWriterDepthLimit),
        core::json::MemberCount::fixed(boot_test::kWriterMemberLimit)};
    return core::json::recognize(text, kLimits).has_value();
}

/// The control characters are written as unicode escapes.
// uses-cert: stamp GOLD 236E-625A-D3E6-C2A6
TEST(QuoteJsonTextTest, EscapesTheControlCharacters)
{
    EXPECT_EQ(boot::quoteJsonText(boot_test::kNulText), boot_test::kQuotedNul);
    EXPECT_EQ(boot::quoteJsonText(boot_test::kLineFeedText),
              boot_test::kQuotedLineFeed);
    EXPECT_EQ(boot::quoteJsonText(boot_test::kLastControlText),
              boot_test::kQuotedLastControl);
}

/// The quote and the backslash keep their short escapes.
// uses-cert: stamp GOLD 8C13-4E8C-60B6-A5AD
TEST(QuoteJsonTextTest, KeepsTheEscapesOfQuoteAndBackslash)
{
    EXPECT_EQ(boot::quoteJsonText("\""), boot_test::kQuotedQuote);
    EXPECT_EQ(boot::quoteJsonText("\\"), boot_test::kQuotedBackslash);
}

/// Ordinary text, UTF-8 included, is not changed.
// uses-cert: stamp GOLD 7A62-98B6-F966-68F9
TEST(QuoteJsonTextTest, LeavesPlainTextUnchanged)
{
    EXPECT_EQ(boot::quoteJsonText(boot_test::kPlainText),
              boot_test::kQuotedPlainText);
}

/// Every control character but the null one gives a text the JSON
/// recogniser accepts.
// uses-cert: stamp GOLD 6A82-394F-DFC1-F1C9
TEST(QuoteJsonTextTest, GivesValidJsonForEveryControlCharacter)
{
    for (char symbol = 1; symbol < ' '; ++symbol) {
        const std::string quoted =
            boot::quoteJsonText(std::string(1, symbol));

        EXPECT_TRUE(isJson(quoted)) << quoted;
    }
}

/// The core recogniser refuses a null character, even written as an escape.
// uses-cert: stamp GOLD 57B6-4539-EB9A-3C15
TEST(QuoteJsonTextTest, WritesANullCharacterTheCoreRecogniserRefuses)
{
    EXPECT_FALSE(isJson(boot::quoteJsonText(boot_test::kNulText)));
}

/// A member with control characters keeps the whole object valid.
// uses-cert: stamp GOLD D6A3-313F-1DC2-220F
TEST(QuoteJsonTextTest, KeepsAnObjectValidJson)
{
    boot::JsonObjectBuilder object;
    object.addText(boot_test::kLineFeedText, boot_test::kLastControlText);

    EXPECT_TRUE(isJson(object.str())) << object.str();
}

}  // namespace
