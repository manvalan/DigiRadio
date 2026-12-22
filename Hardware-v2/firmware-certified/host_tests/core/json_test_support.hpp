// uses-cert: stamp-file GOLD E178-462C-689B-FF58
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
// uses-cert: stamp GOLD 4E80-B883-0AA4-F140
inline void expectValid(std::string_view text)
{
    EXPECT_TRUE(core::json::recognize(text, kTestLimits).has_value()) << text;
}

/// Checks that the text is refused for the given reason.
// uses-cert: stamp GOLD 791B-CA30-519B-834E
inline void expectRefused(std::string_view text,
                          core::json::SyntaxError reason)
{
    const auto result = core::json::recognize(text, kTestLimits);
    ASSERT_FALSE(result.has_value()) << text;
    EXPECT_EQ(result.error(), reason) << text;
}

}  // namespace core_test
