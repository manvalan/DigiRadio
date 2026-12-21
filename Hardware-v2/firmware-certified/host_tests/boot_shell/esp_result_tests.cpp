// uses-cert: stamp-file GOLD D47A-DAD3-5FD3-FB0B
/// @file
/// Tests of the helpers that turn ESP-IDF codes into command results.
#include <cstdint>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "shell_test_constants.hpp"

namespace {

// uses-cert: stamp GOLD 9D39-2FB5-5E1E-A2CA
TEST(EspResult, SuccessCodeIsASuccessfulCommand)
{
    EXPECT_TRUE(boot_shell::statusOf(boot_shell::kEspOk).has_value());
}

// uses-cert: stamp GOLD 120F-592F-AED9-654E
TEST(EspResult, FailureCodeIsKeptAsTheError)
{
    const auto failed =
        boot_shell::statusOf(boot_shell_test::kEspErrInvalidState);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), boot_shell_test::kEspErrInvalidState);
}

// uses-cert: stamp GOLD AC1C-0FC6-5540-CA76
TEST(EspResult, SuccessCodeKeepsTheValue)
{
    const std::uint8_t payload = boot_shell_test::kStoredCount;
    const auto produced = boot_shell::valueOf(boot_shell::kEspOk, payload);
    ASSERT_TRUE(produced.has_value());
    EXPECT_EQ(*produced, boot_shell_test::kStoredCount);
}

// uses-cert: stamp GOLD 24E8-5205-88BB-43C5
TEST(EspResult, FailureCodeDropsTheValue)
{
    const std::uint8_t payload = boot_shell_test::kStoredCount;
    const auto produced =
        boot_shell::valueOf(boot_shell_test::kEspErrNvsFailed, payload);
    ASSERT_FALSE(produced.has_value());
    EXPECT_EQ(produced.error(), boot_shell_test::kEspErrNvsFailed);
}

}  // namespace
