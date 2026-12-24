// uses-cert: stamp-file GOLD 2400-CE8E-C8B1-9C0C
/// @file
/// What the audio SPI host and its devices hold in the driver.
#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "platform/spi_bus_types.hpp"
#include "platform/spi_constants.hpp"
#include "platform/spi_host_api.hpp"

namespace platform {

/// The lines and the devices of the audio SPI host.
// uses-cert: stamp GOLD 8AE6-ADD9-7B5D-89A6
struct SharedSpiWiring {
    /// Lines of the host.
    SpiBusPins pins;
    /// Chips on it.
    SpiAudioDevices devices;
};

/// The host with its devices, set up and taken down as a whole. It keeps
/// track of what a failure left behind, so that the next opening can remove
/// it. Not safe across tasks: SharedSpiBus locks around it.
// uses-cert: stamp GOLD 7D9D-26CD-604B-3C8B
class SpiSession {
public:
    /// The driver must outlive the session. Nothing is called here.
    SpiSession(ISpiHostApi& api, const SharedSpiWiring& wiring) noexcept;

    /// Takes down what is held, then sets up the host and every device.
    [[nodiscard]] PlatformStatus reopen();

    /// One frame on the device of a chip; NotPowered while it is not added.
    [[nodiscard]] PlatformResult<core::Size<core::bytes>> transfer(
        SpiAudioChip chip, const SpiFrame& frame);

private:
    /// Removes the devices, then releases the host, when held.
    [[nodiscard]] PlatformStatus close();

    /// Initializes the host for the longest frame of its devices.
    [[nodiscard]] PlatformStatus initializeHost();

    /// Adds the device of a chip.
    [[nodiscard]] PlatformStatus add(SpiAudioChip chip);

    /// Removes the device of a chip, when added.
    [[nodiscard]] PlatformStatus remove(SpiAudioChip chip);

    ISpiHostApi& api_;
    SharedSpiWiring wiring_;
    bool hostUp_ = false;
    std::array<std::optional<SpiHandleId>, kSpiAudioChipCount> handles_{};
};

}  // namespace platform
