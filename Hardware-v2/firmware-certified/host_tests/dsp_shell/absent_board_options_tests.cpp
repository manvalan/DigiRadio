// uses-cert: stamp-file GOLD D00C-3684-F503-5D71
/// @file
/// Tests of the board options of a board that has no store yet.
#include <gtest/gtest.h>

#include "dsp/i2s_option.hpp"
#include "dsp_shell/absent_board_options.hpp"

namespace {

// uses-cert: stamp GOLD 9E8C-BA7A-0B95-EDD9
TEST(AbsentBoardOptions, ResolvesToI2sOffBecauseAbsent)
{
    const dsp_shell::AbsentBoardOptions options;

    const dsp::EspI2sSetting setting =
        dsp::resolveEspI2sSetting(options.espI2s());

    EXPECT_EQ(setting.value, dsp::Esp32I2s::Off);
    EXPECT_EQ(setting.origin, dsp::OptionOrigin::Absent);
}

}  // namespace
