// uses-cert: stamp-file GOLD 3095-BA2A-BA74-7D4F
/// @file
/// State machine that opens and parks the ESP32 I2S link.
#pragma once

#include <atomic>
#include <cstdint>
#include <span>

#include "aio/i2s_api.hpp"
#include "aio/i2s_error.hpp"
#include "aio/i2s_link_config.hpp"
#include "aio/i2s_preconditions.hpp"
#include "aio/link_guard.hpp"
#include "aio/pcm_frame.hpp"
#include "core/power_epoch.hpp"
#include "platform/gpio_pin.hpp"

namespace aio {

/// The four GPIO lines of the bus.
// uses-cert: stamp GOLD 8602-7E70-1810-83B7
struct I2sPins {
    /// Bit clock.
    platform::IGpioPin& bclk;
    /// Word select.
    platform::IGpioPin& ws;
    /// Data toward the codec.
    platform::IGpioPin& dout;
    /// Data from the codec.
    platform::IGpioPin& din;
};

/// Where the link is.
enum class I2sLinkState : std::uint8_t {
    /// No channel.
    Parked,
    /// No channel, because the board option keeps the I2S off.
    Disabled,
    /// The channel exists and may move samples.
    Open,
    /// The channel exists but lost its clock: the DSP is off or the analog
    /// supply was raised again. Nothing moves until start().
    Stale,
};

/// The ESP32 side of the audio bus. It never powers the analog section: it
/// only opens the channel once others have brought the DSP up. Threads may
/// share it: reads and writes take turns, and start() and stop() wait at
/// most for the one transfer in the driver, never for queued or later ones.
// uses-cert: stamp GOLD 8869-1E17-FD62-C4BE
class I2sLink {
public:
    /// The driver, the conditions and the pins outlive the link.
    // uses-cert: stamp GOLD C0DE-B9C6-3D14-9ED0
    I2sLink(
        II2sApi& api, const II2sPreconditions& conditions,
        const I2sPins& pins, const I2sLinkConfig& config) noexcept
        : api_{api}, conditions_{conditions}, pins_{pins}, config_{config}
    {
    }

    /// Opens the channel when the option and the DSP allow it. A link open
    /// in this power-up is not opened again; one left from an earlier one, or
    /// without a running DSP, is closed first.
    [[nodiscard]] I2sStatus start();

    /// Closes the channel, if any, and floats the four pins.
    [[nodiscard]] I2sStatus stop();

    /// Sends frames on an open link, never waiting without end. Busy while
    /// a start or a stop is waiting.
    [[nodiscard]] I2sResult<FrameCount> write(
        std::span<const PcmFrame> frames);

    /// Receives frames on an open link, never waiting without end. Busy
    /// while a start or a stop is waiting.
    [[nodiscard]] I2sResult<FrameCount> read(std::span<PcmFrame> buffer);

    /// Where the link is now. Only looks: a stale channel is replaced by
    /// start().
    [[nodiscard]] I2sLinkState state() const;

private:
    /// Closes the channel and floats the pins, under the lock.
    [[nodiscard]] I2sStatus shutDown();

    /// Leaves the bus because the board option is off.
    [[nodiscard]] I2sStatus disable();

    /// Closes the channel if there is one.
    void closeIfOpen();

    /// Floats the four pins, going on past failures.
    [[nodiscard]] I2sStatus parkPins();

    /// Asks the driver for the channel, of the given power-up.
    [[nodiscard]] I2sStatus openChannel(core::PowerEpoch now);

    /// Closes and parks a stale channel.
    [[nodiscard]] I2sStatus dropStaleChannel();

    II2sApi& api_;
    const II2sPreconditions& conditions_;
    I2sPins pins_;
    I2sLinkConfig config_;
    LinkGuard guard_;
    /// Atomic, like the epoch, because state() reads it without the lock.
    std::atomic<I2sLinkState> state_{I2sLinkState::Parked};
    /// Power-up of the open channel; meaningless while not open.
    std::atomic<core::PowerEpoch> openedIn_{core::PowerEpoch::first()};
};

}  // namespace aio
