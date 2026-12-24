// uses-cert: stamp-file GOLD 26B8-4B40-A798-2F50
/// @file
/// The single owner of the SPI host that the radio and the DSP share.
#pragma once

#include <cstdint>
#include <mutex>
#include <optional>
#include <span>

#include "core/power_epoch.hpp"
#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "platform/power_epoch_source.hpp"
#include "platform/spi_bus_types.hpp"
#include "platform/spi_device.hpp"
#include "platform/spi_host_api.hpp"
#include "platform/spi_session.hpp"

namespace platform {

/// What the bus works through. Both must outlive it.
// uses-cert: stamp GOLD 8364-1FE6-1346-7C8B
struct SharedSpiSeams {
    /// Driver of the host.
    ISpiHostApi& api;
    /// Analog supply of the chips.
    const IPowerEpochSource& power;
};

/// The analog gate floats the SPI pins when it cuts the power, which detaches
/// them from the host, so the host and every device are set up again before
/// the first frame of each power-on. While the supply is not usable the
/// driver is not called. Any task may move frames: they run one at a time.
// uses-cert: stamp GOLD BCE4-A68C-589E-8E65
class SharedSpiBus {
public:
    /// No pin is touched before a transfer.
    SharedSpiBus(const SharedSpiSeams& seams,
                 const SharedSpiWiring& wiring) noexcept;

    /// One frame on a chip, after the reopening when the power-on is a new
    /// one. NotPowered while the supply is not usable; a failed reopening is
    /// tried again at the next call.
    [[nodiscard]] PlatformResult<core::Size<core::bytes>> transfer(
        SpiAudioChip chip, const SpiFrame& frame);

private:
    /// Reopens the session when it is not of the power-on of now.
    [[nodiscard]] PlatformStatus follow();

    const IPowerEpochSource& power_;
    SpiSession session_;
    std::optional<core::PowerEpoch> opened_;
    std::mutex lock_;
};

/// One chip of a shared bus, as its driver sees it.
// uses-cert: stamp GOLD BC53-45A9-EB55-0FA7
class SharedSpiDevice final : public ISpiDevice {
public:
    /// The bus must outlive the device.
    SharedSpiDevice(SharedSpiBus& bus, SpiAudioChip chip) noexcept;

    /// See the interface and SharedSpiBus::transfer.
    [[nodiscard]] PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override;

private:
    SharedSpiBus& bus_;
    SpiAudioChip chip_;
};

}  // namespace platform
