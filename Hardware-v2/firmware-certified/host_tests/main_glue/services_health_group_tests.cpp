// uses-cert: stamp-file GOLD 09C4-D4F3-826A-3085
/// @file
/// The health group "services" that main builds is accepted: a refused
/// group would leave the whole member null without a word.

#include <gtest/gtest.h>

#include "main_glue/main_glue_rig.hpp"

namespace {

using glue_test::Board;
using glue_test::Radio;

// uses-cert: stamp GOLD 334B-DAAF-A252-7313
TEST(ServicesHealthGroup, TheGroupOfMainIsAccepted)
{
    Board board;
    const Radio radio{board};

    EXPECT_TRUE(radio.side.sections.group.has_value());
}

}  // namespace
