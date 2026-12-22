// uses-cert: stamp-file GOLD FF7F-7B9B-13D2-46F8
/// @file
/// Tests of the JSON escapes, read the way the legacy firmware read them.
#include <gtest/gtest.h>

#include "legacy_test_constants.hpp"
#include "svc/legacy_text.hpp"

/// Each stored text gives what the legacy showed.
// uses-cert: stamp GOLD 7BAF-27C3-4445-B61B
TEST(LegacyTextTest, UnescapesLikeTheLegacyFirmware)
{
    for (const auto& text : legacy_test::kUnescapedTexts) {
        EXPECT_EQ(svc::unescapeLegacyText(text.stored), text.shown)
            << text.stored;
    }
}
