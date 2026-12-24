// uses-cert: stamp-file GOLD F713-82B5-5351-3237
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

// uses-cert: stamp GOLD DD6C-5E5C-115D-FC34
TEST(IdfBootButton, ConfiguresTheBootPinOnce)
{
    boot_shell_test::FakeEspGpioApi gpio;
    const boot_shell::IdfBootButton button{gpio};
    EXPECT_EQ(gpio.state.configureCalls, 1);
    EXPECT_EQ(gpio.state.lastPin, boot::kBootButtonGpio.value());
    EXPECT_TRUE(button.isUsable());
}

// uses-cert: stamp GOLD 6B93-5D4C-9C7E-6AC2
TEST(IdfBootButton, LowLevelIsPressed)
{
    boot_shell_test::FakeEspGpioApi gpio;
    gpio.state.level = boot::kButtonPressedLevel;
    const boot_shell::IdfBootButton button{gpio};
    EXPECT_EQ(button.read(), ButtonLevel::Pressed);
}

// uses-cert: stamp GOLD 20FF-7925-3986-7893
TEST(IdfBootButton, HighLevelIsReleased)
{
    boot_shell_test::FakeEspGpioApi gpio;
    gpio.state.level = boot_shell_test::kReleasedLevel;
    const boot_shell::IdfBootButton button{gpio};
    EXPECT_EQ(button.read(), ButtonLevel::Released);
}

// uses-cert: stamp GOLD 4D8F-9A26-BF78-E4D6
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
