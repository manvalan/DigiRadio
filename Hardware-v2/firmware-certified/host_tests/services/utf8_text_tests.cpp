// uses-cert: stamp-file GOLD 8FE7-7B68-8A70-8CE6
/// @file
/// Tests of the check that a text can be shown: UTF-8, no control bytes.
#include <gtest/gtest.h>

#include "legacy_test_constants.hpp"
#include "svc/utf8_text.hpp"

/// Well-formed text is accepted.
// uses-cert: stamp GOLD 4DF5-D666-8DEC-E1E5
TEST(Utf8TextTest, AcceptsPrintableUtf8)
{
    for (const auto text : legacy_test::kPrintableTexts) {
        EXPECT_TRUE(svc::isPrintableUtf8(text)) << text;
    }
}

/// Broken sequences and control characters are refused.
// uses-cert: stamp GOLD CBBC-53D8-BEAA-4A19
TEST(Utf8TextTest, RefusesBrokenSequencesAndControlCharacters)
{
    for (const auto text : legacy_test::kUnprintableTexts) {
        EXPECT_FALSE(svc::isPrintableUtf8(text)) << text;
    }
}
