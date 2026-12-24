// uses-cert: stamp-file GOLD C92C-11A0-FE19-795E
/// @file
/// Running the recogniser with the limits of the tests.
#pragma once

#include <expected>
#include <string_view>

#include <gtest/gtest.h>

#include "core/json.hpp"
#include "json_test_constants.hpp"

namespace core_test {

/// The limits of the ordinary tests.
inline constexpr core::json::Limits kTestLimits{
    core::Size<core::bytes>{kRoomyBytes},
    core::json::NestingDepth::fixed(kTestDepth),
    core::json::MemberCount::fixed(kTestMembers)};

/// Checks that the text is accepted.
// uses-cert: stamp GOLD 4DA7-093B-1912-4A8D
inline void expectValid(std::string_view text)
{
    EXPECT_TRUE(core::json::recognize(text, kTestLimits).has_value()) << text;
}

/// Checks that the text is refused for the given reason.
// uses-cert: stamp GOLD D4FE-1457-E997-D108
inline void expectRefused(std::string_view text,
                          core::json::SyntaxError reason)
{
    const auto result = core::json::recognize(text, kTestLimits);
    ASSERT_FALSE(result.has_value()) << text;
    EXPECT_EQ(result.error(), reason) << text;
}

}  // namespace core_test
