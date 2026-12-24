// uses-cert: stamp-file GOLD 18BD-3FC8-6D6C-B712
/// @file
/// Tests of the helpers that turn ESP-IDF codes into command results.
#include <cstdint>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "shell_test_constants.hpp"

namespace {

// uses-cert: stamp GOLD 8A28-9BA6-FD67-C0F5
TEST(EspResult, SuccessCodeIsASuccessfulCommand)
{
    EXPECT_TRUE(boot_shell::statusOf(boot_shell::kEspOk).has_value());
}

// uses-cert: stamp GOLD DD76-DFD8-4639-C3BA
TEST(EspResult, FailureCodeIsKeptAsTheError)
{
    const auto failed =
        boot_shell::statusOf(boot_shell_test::kEspErrInvalidState);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), boot_shell_test::kEspErrInvalidState);
}

// uses-cert: stamp GOLD A752-B572-0229-75A3
TEST(EspResult, SuccessCodeKeepsTheValue)
{
    const std::uint8_t payload = boot_shell_test::kStoredCount;
    const auto produced = boot_shell::valueOf(boot_shell::kEspOk, payload);
    ASSERT_TRUE(produced.has_value());
    EXPECT_EQ(*produced, boot_shell_test::kStoredCount);
}

// uses-cert: stamp GOLD A77B-4993-4828-6649
TEST(EspResult, FailureCodeDropsTheValue)
{
    const std::uint8_t payload = boot_shell_test::kStoredCount;
    const auto produced =
        boot_shell::valueOf(boot_shell_test::kEspErrNvsFailed, payload);
    ASSERT_FALSE(produced.has_value());
    EXPECT_EQ(produced.error(), boot_shell_test::kEspErrNvsFailed);
}

}  // namespace

/// A FreeRTOS call that returns pdPASS is a success with no value.
// uses-cert: stamp GOLD E3AE-1FA2-172A-49A9
TEST(EspResultTest, FreeRtosPassIsSuccess)
{
    EXPECT_TRUE(boot_shell::statusOfFreeRtos(boot_shell::kFreeRtosPass));
}

/// Any other FreeRTOS return is a failure reported as the generic code.
// uses-cert: stamp GOLD 27F9-7E7E-E005-90DD
TEST(EspResultTest, OtherFreeRtosReturnIsTheGenericFailure)
{
    const auto failed = boot_shell::statusOfFreeRtos(0);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), boot_shell::kEspFail);
}
