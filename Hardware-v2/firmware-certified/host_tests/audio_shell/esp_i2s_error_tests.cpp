// uses-cert: stamp-file GOLD EECA-17BA-12E0-3464
/// @file
/// Host tests of the mapping from ESP-IDF codes to link errors.

#include <gtest/gtest.h>

#include "audio_shell/esp_i2s_error.hpp"
#include "audio_shell_test_constants.hpp"

// uses-cert: stamp GOLD 721D-F5CB-BE0F-4294
TEST(EspI2sError, ATimeoutCodeIsATimeout)
{
    EXPECT_EQ(
        aio_shell::i2sErrorOf(aio_shell_test::kIdfTimeoutCode),
        aio::I2sError::Timeout);
}

// uses-cert: stamp GOLD 8E1F-9695-0B8F-37FD
TEST(EspI2sError, AnyOtherCodeIsAnIoFailure)
{
    EXPECT_EQ(
        aio_shell::i2sErrorOf(aio_shell_test::kIdfFailCode),
        aio::I2sError::IoFailed);
    EXPECT_EQ(
        aio_shell::i2sErrorOf(aio_shell_test::kIdfInvalidStateCode),
        aio::I2sError::IoFailed);
}
