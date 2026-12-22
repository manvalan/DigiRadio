// uses-cert: stamp-file GOLD 8B4C-FABB-2515-7874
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
// uses-cert: stamp GOLD 41EE-449D-B3D3-8609
struct SpiQueueDepth {
    /// Number of transactions.
    std::uint8_t transactions;
};

/// The clock and data lines of an SPI host.
// uses-cert: stamp GOLD 04F9-0051-19D4-6C85
struct SpiBusPins {
    /// Clock.
    core::GpioNumber sclk;
    /// Data toward the chips.
    core::GpioNumber mosi;
    /// Data from the chips.
    core::GpioNumber miso;
};

/// What a host is initialized with.
// uses-cert: stamp GOLD 0EFD-C099-DC51-A17E
struct SpiBusSetup {
    /// Lines of the host.
    SpiBusPins pins;
    /// Longest frame any of its devices moves.
    core::Size<core::bytes> maxTransfer;
};

/// One device of the host.
// uses-cert: stamp GOLD BE31-E93E-8DD9-5C4D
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
// uses-cert: stamp GOLD DAAF-49FF-58C4-CEFF
struct SpiHandleTag {
    /// Integer of the id.
    using Rep = std::uint8_t;
};

/// Names a device while it is added to the host.
using SpiHandleId = core::Id<SpiHandleTag>;

/// The buffers of one full duplex frame.
// uses-cert: stamp GOLD 6099-B355-0154-1F28
struct SpiFrame {
    /// Bytes to clock out.
    std::span<const std::uint8_t> out;
    /// Room for the bytes clocked in; empty to store none.
    std::span<std::uint8_t> in;
};

/// The chips that share the audio SPI host.
enum class SpiAudioChip : std::uint8_t { Tuner, Dsp };

/// The settings of the chips of the audio SPI host.
// uses-cert: stamp GOLD A33B-EABC-F680-DD90
struct SpiAudioDevices {
    /// Si4684.
    SpiDeviceConfig tuner;
    /// ADAU1452.
    SpiDeviceConfig dsp;
};

}  // namespace platform
