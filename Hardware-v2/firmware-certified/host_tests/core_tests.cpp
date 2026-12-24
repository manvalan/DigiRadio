// uses-cert: stamp-file GOLD C9CF-BA8E-CEE2-BC01
/// @file
/// Host tests of the core component.

#include <string>

#include <gtest/gtest.h>

#include "core/constants.hpp"
#include "core/identity.hpp"

// uses-cert: stamp GOLD 6786-4072-634D-E130
TEST(Identity, SkeletonNameIsTheNamedConstant)
{
    EXPECT_EQ(std::string(core::skeleton_name()), core::kSkeletonName);
}
