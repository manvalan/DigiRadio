// uses-cert: stamp-file GOLD 3D38-5137-617F-CDE2
/// @file
/// Wiring of the audio SPI host. This file holds values only, so that every
/// number has one name.
#pragma once

#include <cstddef>

#include "platform/board_constants.hpp"
#include "platform/spi_bus_types.hpp"

namespace platform {

/// Lines of the host shared by the radio and the DSP.
constexpr SpiBusPins kSpiAudioPins{kPinSpiSclk, kPinSpiMosi, kPinSpiMiso};

/// Chips that share that host.
constexpr std::size_t kSpiAudioChipCount = 2;

}  // namespace platform
