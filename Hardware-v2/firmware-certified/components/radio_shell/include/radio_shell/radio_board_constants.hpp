// uses-cert: stamp-file GOLD 0F6D-4FFC-44C1-904E
/// @file
/// How the board is wired to the Si4684, as the legacy firmware drove it.
#pragma once

#include "core/quantity.hpp"
#include "platform/board_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/spi_bus_types.hpp"
#include "radio/image_source_choice.hpp"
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


/// Which copy of the images a boot tries first. While U3 is read by
/// bit-bang (about 25 KB/s, some 40 s for a DAB boot) the internal store
/// comes first and U3 keeps the second, verified copy (Architetto, 24/12
/// 07:00 UTC). U3First once a fast read is measured within 3 s.
constexpr radio::SourcePriority kImagePriority =
    radio::SourcePriority::InternalFirst;

}  // namespace radio_shell
