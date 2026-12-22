// uses-cert: stamp-file GOLD 1BF8-4487-3F2A-D2DD
/// @file
/// The settings of the ADAU1452 on the shared SPI host.

#include <gtest/gtest.h>

#include "adau_spi_test_constants.hpp"
#include "dsp/adau_spi_device.hpp"

/// Chip select 20, mode 3, 10 MHz, and room for a whole block.
// uses-cert: stamp GOLD D7F8-3B63-6768-F023
TEST(AdauSpiDevice, IsTheLegacyWiring)
{
    EXPECT_EQ(dsp::kAdauSpiDevice.cs, platform::kPinAdauCs);
    EXPECT_EQ(dsp::kAdauSpiDevice.mode, platform::SpiMode::Mode3);
    EXPECT_EQ(dsp::kAdauSpiDevice.clock.value(), dsp_test::kPrePllClockHz);
    EXPECT_EQ(dsp::kAdauSpiDevice.maxTransfer,
              platform::byteCount(dsp_test::kLongestFrame));
}
