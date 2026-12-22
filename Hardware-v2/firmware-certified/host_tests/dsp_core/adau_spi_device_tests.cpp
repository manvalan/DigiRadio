// uses-cert: stamp-file GOLD B80E-FB9E-2253-4FB7
/// @file
/// The settings of the ADAU1452 on the shared SPI host.

#include <gtest/gtest.h>

#include "adau_spi_test_constants.hpp"
#include "dsp/adau_spi_device.hpp"

/// Chip select 20, mode 3, 10 MHz, and room for a whole block.
// uses-cert: stamp GOLD 507E-63CC-950D-4F72
TEST(AdauSpiDevice, IsTheLegacyWiring)
{
    EXPECT_EQ(dsp::kAdauSpiDevice.cs, platform::kPinAdauCs);
    EXPECT_EQ(dsp::kAdauSpiDevice.mode, platform::SpiMode::Mode3);
    EXPECT_EQ(dsp::kAdauSpiDevice.clock.value(), dsp_test::kLegacyClockHz);
    EXPECT_EQ(dsp::kAdauSpiDevice.maxTransfer,
              platform::byteCount(dsp_test::kLongestFrame));
}
