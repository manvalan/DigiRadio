// uses-cert: stamp-file GOLD C9EA-881B-D2D9-2F65
/// @file
/// What the app's TunerStatusResponse cannot be decoded without.
#pragma once

#include <gtest/gtest.h>

#include "api/json_reader.hpp"

namespace api_test {

/// The members the app cannot do without are present and typed.
// uses-cert: stamp GOLD 8356-C929-6F97-DC64
inline void expectRequiredMembers(const api::JsonObject &status)
{
    EXPECT_TRUE(status.boolean("booted").has_value());
    EXPECT_TRUE(status.text("band").has_value());
    EXPECT_TRUE(status.boolean("locked").has_value());
    EXPECT_TRUE(status.integer("volume").has_value());
}

}  // namespace api_test
