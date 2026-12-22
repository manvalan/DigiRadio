// uses-cert: stamp-file GOLD 4758-0F9D-1080-C1B9
/// @file
/// Tests of the BOOT button: the pin is configured once with the pull-up,
/// a low level is a press, and an unusable pin reads as released.
#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/button.hpp"
#include "boot_shell/idf_boot_button.hpp"
#include "fake_esp_board.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::ButtonLevel;

// uses-cert: stamp GOLD 9445-A78F-1237-CF13
TEST(IdfBootButton, ConfiguresTheBootPinOnce)
{
    boot_shell_test::FakeEspGpioApi gpio;
    const boot_shell::IdfBootButton button{gpio};
    EXPECT_EQ(gpio.state.configureCalls, 1);
    EXPECT_EQ(gpio.state.lastPin, boot::kBootButtonGpio.value());
    EXPECT_TRUE(button.isUsable());
}

// uses-cert: stamp GOLD F2D8-FCC9-7472-6623
TEST(IdfBootButton, LowLevelIsPressed)
{
    boot_shell_test::FakeEspGpioApi gpio;
    gpio.state.level = boot::kButtonPressedLevel;
    const boot_shell::IdfBootButton button{gpio};
    EXPECT_EQ(button.read(), ButtonLevel::Pressed);
}

// uses-cert: stamp GOLD AD71-FD20-BFFC-FEB0
TEST(IdfBootButton, HighLevelIsReleased)
{
    boot_shell_test::FakeEspGpioApi gpio;
    gpio.state.level = boot_shell_test::kReleasedLevel;
    const boot_shell::IdfBootButton button{gpio};
    EXPECT_EQ(button.read(), ButtonLevel::Released);
}

// uses-cert: stamp GOLD 44FF-9FF1-D062-07F3
TEST(IdfBootButton, FailedConfigurationIsUnusableAndReadsReleased)
{
    boot_shell_test::FakeEspGpioApi gpio;
    gpio.state.configureResult = boot_shell_test::kEspErrInvalidArg;
    gpio.state.level = boot::kButtonPressedLevel;
    const boot_shell::IdfBootButton button{gpio};
    EXPECT_FALSE(button.isUsable());
    EXPECT_EQ(button.read(), ButtonLevel::Released);
}

}  // namespace
