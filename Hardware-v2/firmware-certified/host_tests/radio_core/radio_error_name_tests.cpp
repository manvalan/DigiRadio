// uses-cert: stamp-file GOLD C7C3-AB5C-289A-55A3
/// @file
/// Host tests of the names of the radio errors.

#include <gtest/gtest.h>

#include "health_test_constants.hpp"
#include "radio/radio_error_name.hpp"

namespace {

// uses-cert: stamp GOLD A5FA-EE3C-6F85-0A63
TEST(RadioErrorName, namesEveryError)
{
    for (const auto& [error, name] : radio_test::kErrorNames) {
        EXPECT_EQ(radio::radioErrorName(error), name);
    }
}

}  // namespace
