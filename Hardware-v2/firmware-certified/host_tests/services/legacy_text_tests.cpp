// uses-cert: stamp-file GOLD FE33-29C3-30BC-EDC4
/// @file
/// Tests of the JSON escapes, read the way the legacy firmware read them.
#include <gtest/gtest.h>

#include "legacy_test_constants.hpp"
#include "svc/legacy_text.hpp"

/// Each stored text gives what the legacy showed.
// uses-cert: stamp GOLD 1A91-1748-0AC1-B996
TEST(LegacyTextTest, UnescapesLikeTheLegacyFirmware)
{
    for (const auto& text : legacy_test::kUnescapedTexts) {
        EXPECT_EQ(svc::unescapeLegacyText(text.stored), text.shown)
            << text.stored;
    }
}
