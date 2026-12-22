// uses-cert: stamp-file GOLD 9FE3-1ED1-9946-5055
/// @file
/// Tests of the board options of a board that has no store yet.
#include <gtest/gtest.h>

#include "dsp/i2s_option.hpp"
#include "dsp_shell/absent_board_options.hpp"

namespace {

// uses-cert: stamp GOLD A894-066F-F91E-5F20
TEST(AbsentBoardOptions, ResolvesToI2sOffBecauseAbsent)
{
    const dsp_shell::AbsentBoardOptions options;

    const dsp::EspI2sSetting setting =
        dsp::resolveEspI2sSetting(options.espI2s());

    EXPECT_EQ(setting.value, dsp::Esp32I2s::Off);
    EXPECT_EQ(setting.origin, dsp::OptionOrigin::Absent);
}

}  // namespace
