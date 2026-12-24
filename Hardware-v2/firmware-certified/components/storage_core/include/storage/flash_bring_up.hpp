// uses-cert: stamp-file GOLD A888-10B7-52B1-D5A2
/// @file
/// Brings a SPI NOR to a state in which it can be asked and used: awake and
/// with no write running. It never programs or erases.
#pragma once

#include "platform/platform_error.hpp"
#include "platform/spi_device.hpp"
#include "storage/spi_nor_flash.hpp"
#include "storage/u3_constants.hpp"
#include "storage/yield.hpp"

namespace storage {

/// Wake-up and settling of one flash on its bus.
// uses-cert: stamp GOLD A9E1-F3C6-217B-F61B
class FlashBringUp {
public:
    /// Works with the parts, which must outlive this object.
    // uses-cert: stamp GOLD 10BA-0BB9-34BA-5049
    explicit FlashBringUp(const SpiNorFlash::Parts& parts) noexcept
        : spi_{parts.spi}, yield_{parts.yield}, clock_{parts.clock}
    {
    }

    /// Releases the part from deep power-down and waits, yielding.
    [[nodiscard]] platform::PlatformStatus wake();

    /// Waits, yielding, until the status register shows no write running.
    /// Fails with Timeout after kSectorEraseTimeoutMs.
    [[nodiscard]] platform::PlatformStatus settle();

private:
    /// Whether the write-in-progress bit is set.
    [[nodiscard]] platform::PlatformResult<bool> writing();

    platform::ISpiDevice& spi_;
    IYield& yield_;
    IClock& clock_;
};

}  // namespace storage
