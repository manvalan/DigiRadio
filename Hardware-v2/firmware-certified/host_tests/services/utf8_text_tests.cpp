// uses-cert: stamp-file GOLD 2A5A-49B7-C221-0491
/// @file
/// Tests of the check that a text can be shown: UTF-8, no control bytes.
#include <gtest/gtest.h>

#include "legacy_test_constants.hpp"
#include "svc/utf8_text.hpp"

/// Well-formed text is accepted.
// uses-cert: stamp GOLD AE78-8326-34C2-2245
TEST(Utf8TextTest, AcceptsPrintableUtf8)
{
    for (const auto text : legacy_test::kPrintableTexts) {
        EXPECT_TRUE(svc::isPrintableUtf8(text)) << text;
    }
}

/// Broken sequences and control characters are refused.
// uses-cert: stamp GOLD 747B-7A52-1D08-B320
TEST(Utf8TextTest, RefusesBrokenSequencesAndControlCharacters)
{
    for (const auto text : legacy_test::kUnprintableTexts) {
        EXPECT_FALSE(svc::isPrintableUtf8(text)) << text;
    }
}
