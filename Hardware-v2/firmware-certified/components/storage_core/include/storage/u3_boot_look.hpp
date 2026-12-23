// uses-cert: stamp-file GOLD 56D7-01A4-F06B-931E
/// @file
/// The one look at U3 of a boot: open SPI3, read the part with a raw device
/// and take that device off the bus, so that esp_flash may own it.
#pragma once

#include <optional>

#include "platform/platform_error.hpp"
#include "platform/spi_bus_types.hpp"
#include "platform/spi_host_api.hpp"
#include "storage/spi_nor_flash.hpp"
#include "storage/u3_pads.hpp"
#include "storage/u3_probe.hpp"
#include "storage/yield.hpp"

namespace storage {

/// What the look found.
// uses-cert: stamp GOLD 60C2-7C1E-AC1A-3C7A
struct U3Look {
    /// OK only for an accepted part that was read and is idle. NotPowered
    /// when SPI3 did not open.
    platform::PlatformStatus outcome;
    /// What the driver knew of the part.
    FlashIdentity identity;
    /// For the filesystem. It is ReadFailed, so that nothing is attached,
    /// whenever the raw device may still be on the bus.
    U3Probe probe;
    /// DO with CS high before SPI3 opened; nothing when the look stopped
    /// before the part was read.
    std::optional<DoSample> idle{};
};

/// Looks at U3 once per boot. No raw driver of U3 survives the look. SPI3
/// stays initialised for esp_flash. Call it from the boot task only, before
/// anything attaches U3.
// uses-cert: stamp GOLD 3B13-1566-B144-3C75
class U3BootLook {
public:
    /// What the look works with. All must outlive it.
    // uses-cert: stamp GOLD ABB9-972E-4F48-480C
    struct Parts {
        /// The driver of SPI3.
        platform::ISpiHostApi& spi;
        /// The pads of U3.
        IU3Pads& pads;
        /// Gives the processor away while the part wakes or writes.
        IYield& yield;
        /// Measures the wait.
        IClock& clock;
    };

    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD B7CB-6621-977E-948A
    explicit U3BootLook(const Parts& parts) noexcept : parts_{parts} {}

    /// Looks at the first call; a later one answers the same and touches
    /// nothing, because esp_flash owns U3 by then.
    [[nodiscard]] const U3Look& look();

private:
    /// Opens the bus, reads through a raw device and removes it.
    [[nodiscard]] U3Look lookOnce();

    /// Recovers the part, releases the pads, then initialises SPI3.
    [[nodiscard]] platform::PlatformResult<DoSample> open();

    /// Reads the part through the added device.
    [[nodiscard]] U3Look readThrough(platform::SpiHandleId id);

    Parts parts_;
    std::optional<U3Look> found_;
};

}  // namespace storage
