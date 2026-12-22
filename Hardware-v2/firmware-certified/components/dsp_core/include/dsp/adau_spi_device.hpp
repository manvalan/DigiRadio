// uses-cert: stamp-file GOLD 37B0-3569-E3C1-56BD
/// @file
/// The ADAU1452 on the shared SPI host, as the legacy firmware drove it.
/// This file holds values only.
#pragma once

#include "core/quantity.hpp"
#include "dsp/dsp_constants.hpp"
#include "platform/board_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/spi_bus_types.hpp"

namespace dsp {

/// Chip select, 10 MHz, CPOL = CPHA = 1; its longest frame is a header and
/// one largest block.
constexpr platform::SpiDeviceConfig kAdauSpiDevice{
    platform::kPinAdauCs,
    core::Frequency<core::Hz>{10000000},
    platform::SpiMode::Mode3,
    {1},
    platform::byteCount(kFrameMaxBytes)};

}  // namespace dsp
