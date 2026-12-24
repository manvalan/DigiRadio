// uses-cert: stamp-file GOLD 4483-3625-FD19-9E47
/// @file
/// The settings of an SPI host and of the devices that share it.
#pragma once

#include <cstdint>
#include <span>

#include "core/gpio_number.hpp"
#include "core/id.hpp"
#include "core/quantity.hpp"

namespace platform {

/// The SPI hosts the board uses: the one of the radio and the DSP, and the
/// one of the external flash.
enum class SpiHostId : std::uint8_t { Audio, ExtFlash };

/// Polarity and phase of the SPI clock, numbered as the data sheets do.
enum class SpiMode : std::uint8_t { Mode0, Mode1, Mode2, Mode3 };

/// Transactions that may wait in the driver queue of one device.
// uses-cert: stamp GOLD F0BD-630C-4DCB-4174
struct SpiQueueDepth {
    /// Number of transactions.
    std::uint8_t transactions;
};

/// The clock and data lines of an SPI host.
// uses-cert: stamp GOLD 2B3D-7F18-BD51-C98D
struct SpiBusPins {
    /// Clock.
    core::GpioNumber sclk;
    /// Data toward the chips.
    core::GpioNumber mosi;
    /// Data from the chips.
    core::GpioNumber miso;
};

/// What a host is initialized with.
// uses-cert: stamp GOLD 2D60-F6DB-DDEA-8591
struct SpiBusSetup {
    /// Lines of the host.
    SpiBusPins pins;
    /// Longest frame any of its devices moves.
    core::Size<core::bytes> maxTransfer;
};

/// One device of the host.
// uses-cert: stamp GOLD 801E-8810-04E4-1952
struct SpiDeviceConfig {
    /// Chip select line.
    core::GpioNumber cs;
    /// Clock rate.
    core::Frequency<core::Hz> clock;
    /// Clock polarity and phase.
    SpiMode mode;
    /// Driver queue.
    SpiQueueDepth queue;
    /// Longest frame the device moves.
    core::Size<core::bytes> maxTransfer;
};

/// The family of the ids of the devices added to a host.
// uses-cert: stamp GOLD 3185-D672-E0B9-C5B2
struct SpiHandleTag {
    /// Integer of the id.
    using Rep = std::uint8_t;
};

/// Names a device while it is added to the host.
using SpiHandleId = core::Id<SpiHandleTag>;

/// The buffers of one full duplex frame.
// uses-cert: stamp GOLD 2DE7-E3FD-D628-9C69
struct SpiFrame {
    /// Bytes to clock out.
    std::span<const std::uint8_t> out;
    /// Room for the bytes clocked in; empty to store none.
    std::span<std::uint8_t> in;
};

/// The chips that share the audio SPI host.
enum class SpiAudioChip : std::uint8_t { Tuner, Dsp };

/// The settings of the chips of the audio SPI host.
// uses-cert: stamp GOLD 2E2E-B966-6347-E939
struct SpiAudioDevices {
    /// Si4684.
    SpiDeviceConfig tuner;
    /// ADAU1452.
    SpiDeviceConfig dsp;
};

}  // namespace platform
