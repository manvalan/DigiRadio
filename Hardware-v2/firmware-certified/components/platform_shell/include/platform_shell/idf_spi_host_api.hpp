// uses-cert: stamp-file GOLD E7D3-558D-6A25-3182
/// @file
/// ESP-IDF implementation of the audio SPI host.
#pragma once

#include <array>

#include "core/quantity.hpp"
#include "driver/spi_master.h"
#include "platform/platform_error.hpp"
#include "platform/spi_bus_types.hpp"
#include "platform/spi_constants.hpp"
#include "platform/spi_host_api.hpp"

namespace platform_shell {

/// One SPI host through the ESP-IDF master driver: Audio is SPI2, ExtFlash
/// is SPI3. Compiled for the target only.
// uses-cert: stamp GOLD 1015-1093-0C69-6AF2
class IdfSpiHostApi final : public platform::ISpiHostApi {
public:
    /// Names the host without touching it. Audio when none is named: the
    /// shared host of the tuner and the DSP.
    explicit IdfSpiHostApi(
        platform::SpiHostId host = platform::SpiHostId::Audio) noexcept;

    /// See the interface.
    [[nodiscard]] platform::PlatformStatus initialize(
        const platform::SpiBusSetup& setup) override;

    /// See the interface.
    [[nodiscard]] platform::PlatformStatus release() override;

    /// See the interface; BadArgument when no place is left.
    [[nodiscard]] platform::PlatformResult<platform::SpiHandleId> addDevice(
        const platform::SpiDeviceConfig& config) override;

    /// See the interface.
    [[nodiscard]] platform::PlatformStatus removeDevice(
        platform::SpiHandleId device) override;

    /// See the interface.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        platform::SpiHandleId device,
        const platform::SpiFrame& frame) override;

private:
    /// The driver handle of an added device; null for any other id.
    [[nodiscard]] spi_device_handle_t handleOf(
        platform::SpiHandleId device) const noexcept;

    spi_host_device_t host_;
    std::array<spi_device_handle_t, platform::kSpiAudioChipCount> handles_{};
};

}  // namespace platform_shell
