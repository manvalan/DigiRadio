// uses-cert: stamp-file GOLD AC8E-D39E-0092-B69F
/// @file
/// A shared SPI bus with its two chips over fakes.
#pragma once

#include <array>
#include <cstdint>

#include "fake_power_epoch_source.hpp"
#include "fake_spi_host_api.hpp"
#include "platform/shared_spi_bus.hpp"
#include "platform/spi_constants.hpp"
#include "shared_spi_test_constants.hpp"

namespace platform_test {

/// A device of the rig on the given chip select.
// uses-cert: stamp GOLD 55FE-AF2E-5F4B-4BAB
constexpr platform::SpiDeviceConfig rigDevice(core::GpioNumber cs,
                                              std::size_t longest)
{
    return {cs,
            core::Frequency<core::Hz>{kRigClockHz},
            platform::SpiMode::Mode0,
            {1},
            platform::byteCount(longest)};
}

/// Fakes, bus and the two devices.
// uses-cert: stamp GOLD 2A16-40EB-A930-BCE8
struct SharedSpiRig {
    /// Driver of the host.
    FakeSpiHostApi api;
    /// Analog supply.
    FakePowerEpochSource power;
    /// Unit under test.
    platform::SharedSpiBus bus{
        {api, power},
        {platform::kSpiAudioPins,
         {rigDevice(platform::kPinSi4684Cs, kShortFrame),
          rigDevice(platform::kPinAdauCs, kLongFrame)}}};
    /// Device of the tuner.
    platform::SharedSpiDevice tuner{bus, platform::SpiAudioChip::Tuner};
    /// Device of the DSP.
    platform::SharedSpiDevice dsp{bus, platform::SpiAudioChip::Dsp};

    /// One byte to a device; true when it moved.
    // uses-cert: stamp GOLD 2319-E3D8-1CB9-AACE
    [[nodiscard]] static bool send(platform::SharedSpiDevice& device)
    {
        const std::array<std::uint8_t, 1> frame{};
        return device.transfer(frame, {}).has_value();
    }
};

}  // namespace platform_test
