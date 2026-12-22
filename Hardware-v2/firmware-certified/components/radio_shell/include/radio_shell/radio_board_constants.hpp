// uses-cert: stamp-file GOLD 8FE0-9B39-3FED-510D
/// @file
/// How the board is wired to the Si4684, as the legacy firmware drove it.
#pragma once

#include "core/quantity.hpp"
#include "platform/board_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/spi_bus_types.hpp"
#include "radio/radio_constants.hpp"

namespace radio_shell {

/// The Si4684 on the shared SPI host; its longest frame is a host load.
constexpr platform::SpiDeviceConfig kRadioSpiDevice{
    platform::kPinSi4684Cs,
    core::Frequency<core::Hz>{10000000},
    platform::SpiMode::Mode0,
    {1},
    platform::byteCount(radio::kHostLoadHeaderBytes +
                        radio::kMaxHostLoadPayload)};

}  // namespace radio_shell
