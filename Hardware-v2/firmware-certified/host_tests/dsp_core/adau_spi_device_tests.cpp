// uses-cert: stamp-file GOLD B3AE-3A9D-963B-5845
/// @file
/// The settings of the ADAU1452 on the shared SPI host.

#include <gtest/gtest.h>

#include "adau_spi_test_constants.hpp"
#include "dsp/adau_spi_device.hpp"

/// Chip select 20, mode 3, 10 MHz, and room for a whole block.
// uses-cert: stamp GOLD D810-F095-CF11-0B85
TEST(AdauSpiDevice, IsTheLegacyWiring)
{
    EXPECT_EQ(dsp::kAdauSpiDevice.cs, platform::kPinAdauCs);
    EXPECT_EQ(dsp::kAdauSpiDevice.mode, platform::SpiMode::Mode3);
    EXPECT_EQ(dsp::kAdauSpiDevice.clock.value(), dsp_test::kPrePllClockHz);
    EXPECT_EQ(dsp::kAdauSpiDevice.maxTransfer,
              platform::byteCount(dsp_test::kLongestFrame));
}
