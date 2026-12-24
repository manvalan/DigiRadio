// uses-cert: stamp-file GOLD 9EF2-505B-AC63-1A7A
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

/// Fastest SPI clock before the PLL locks: ADAU1452 datasheet Rev D, p. 47,
/// "the SPI clock must not exceed 3.072 MHz until the PLL lock completes".
constexpr core::Frequency<core::Hz> kAdauPrePllMaxClock{3072000};

/// One clock for the whole life of the device, because the start-up (CS
/// pulses, soft reset, PLL write, read of 0xF004) runs before the lock. A
/// 60 KB download takes about 0.2 s at this rate.
constexpr core::Frequency<core::Hz> kAdauSpiClock{2500000};

static_assert(kAdauSpiClock.value() <= kAdauPrePllMaxClock.value(),
              "the ADAU1452 SPI clock must stay below 3.072 MHz before lock");

/// Chip select, kAdauSpiClock, CPOL = CPHA = 1; its longest frame is a
/// header and one largest block.
constexpr platform::SpiDeviceConfig kAdauSpiDevice{
    platform::kPinAdauCs,
    kAdauSpiClock,
    platform::SpiMode::Mode3,
    {1},
    platform::byteCount(kFrameMaxBytes)};

}  // namespace dsp
