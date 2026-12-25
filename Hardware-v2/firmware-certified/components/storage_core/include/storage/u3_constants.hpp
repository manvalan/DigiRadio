// uses-cert: stamp-file GOLD D399-F53B-2C02-240E
/// @file
/// Bring-up command, waits and bus of U3. This file holds values only.
#pragma once

#include <array>
#include <cstdint>

#include "core/quantity.hpp"
#include "platform/board_constants.hpp"
#include "platform/spi_bus_types.hpp"
#include "storage/jedec_id.hpp"

namespace storage {

/// Release from Deep Power-Down: wakes a part that an earlier run, or the
/// safe firmware, left asleep. It writes nothing.
inline constexpr std::uint8_t kOpReleasePowerDown = 0xAB;

/// Wait after the release. tRES1 of the accepted parts was not found by the
/// research (FS12) and is in the microseconds; 20 ms is two ticks at HZ
/// 100, so at least one whole tick passes.
inline constexpr std::uint32_t kReleaseWaitMs = 20;

/// Pause between two tries at the pads of U3 while another user holds
/// them; on the board it rounds up to one tick.
inline constexpr core::Delay<core::ms> kPadRetryStep{1};

/// The parts that may hold the filesystem.
inline constexpr std::array kU3Parts{FlashPart::Gd25q128,
                                     FlashPart::W25q128jv};

/// Longest frame of SPI3, the driver default with DMA. esp_flash splits its
/// transfers to fit it.
inline constexpr core::Size<core::bytes> kU3MaxTransfer{4092};

/// SPI3 on the pins of U3.
inline constexpr platform::SpiBusSetup kU3BusSetup{
    {platform::kPinExtFlashSclk, platform::kPinExtFlashMosi,
     platform::kPinExtFlashMiso},
    kU3MaxTransfer};

/// The raw device of the boot look, at the slowest clock of esp_flash.
inline constexpr platform::SpiDeviceConfig kU3RawDevice{
    platform::kPinExtFlashCs, core::Frequency<core::Hz>{1000000},
    platform::SpiMode::Mode0, {1}, kU3MaxTransfer};

}  // namespace storage
