// uses-cert: stamp-file GOLD ECF7-AE4C-A4CB-CD4E
/// @file
/// Host tests of the core component.

#include <string>

#include <gtest/gtest.h>

#include "core/constants.hpp"
#include "core/identity.hpp"

// uses-cert: stamp GOLD EBE5-C939-5B81-83AC
TEST(Identity, SkeletonNameIsTheNamedConstant)
{
    EXPECT_EQ(std::string(core::skeleton_name()), core::kSkeletonName);
}
