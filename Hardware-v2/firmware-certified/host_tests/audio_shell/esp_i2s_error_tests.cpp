// uses-cert: stamp-file GOLD 8366-75D7-BAF9-6EDF
/// @file
/// Host tests of the mapping from ESP-IDF codes to link errors.

#include <gtest/gtest.h>

#include "audio_shell/esp_i2s_error.hpp"
#include "audio_shell_test_constants.hpp"

// uses-cert: stamp GOLD EC33-E80B-294A-859C
TEST(EspI2sError, ATimeoutCodeIsATimeout)
{
    EXPECT_EQ(
        aio_shell::i2sErrorOf(aio_shell_test::kIdfTimeoutCode),
        aio::I2sError::Timeout);
}

// uses-cert: stamp GOLD EBD6-0182-837C-5BE8
TEST(EspI2sError, AnyOtherCodeIsAnIoFailure)
{
    EXPECT_EQ(
        aio_shell::i2sErrorOf(aio_shell_test::kIdfFailCode),
        aio::I2sError::IoFailed);
    EXPECT_EQ(
        aio_shell::i2sErrorOf(aio_shell_test::kIdfInvalidStateCode),
        aio::I2sError::IoFailed);
}
