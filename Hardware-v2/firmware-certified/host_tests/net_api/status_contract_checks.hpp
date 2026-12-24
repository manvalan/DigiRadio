// uses-cert: stamp-file GOLD C87B-B0DE-DDFF-BE4C
/// @file
/// What the app's TunerStatusResponse cannot be decoded without.
#pragma once

#include <gtest/gtest.h>

#include "api/json_reader.hpp"

namespace api_test {

/// The members the app cannot do without are present and typed.
// uses-cert: stamp GOLD DC73-6C68-8409-3CE7
inline void expectRequiredMembers(const api::JsonObject &status)
{
    EXPECT_TRUE(status.boolean("booted").has_value());
    EXPECT_TRUE(status.text("band").has_value());
    EXPECT_TRUE(status.boolean("locked").has_value());
    EXPECT_TRUE(status.integer("volume").has_value());
}

}  // namespace api_test
