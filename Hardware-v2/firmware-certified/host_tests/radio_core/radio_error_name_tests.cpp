// uses-cert: stamp-file GOLD 66BA-FF85-38E1-1D6D
/// @file
/// Host tests of the names of the radio errors.

#include <gtest/gtest.h>

#include "health_test_constants.hpp"
#include "radio/radio_error_name.hpp"

namespace {

// uses-cert: stamp GOLD BFA2-E619-A817-5BE5
TEST(RadioErrorName, namesEveryError)
{
    for (const auto& [error, name] : radio_test::kErrorNames) {
        EXPECT_EQ(radio::radioErrorName(error), name);
    }
}

}  // namespace
