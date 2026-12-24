// uses-cert: stamp-file GOLD 8664-2C85-7F88-A29A
/// @file
/// State machine that opens and parks the ESP32 I2S link.
#pragma once

#include <cstdint>
#include <span>

#include "aio/i2s_api.hpp"
#include "aio/i2s_error.hpp"
#include "aio/i2s_link_config.hpp"
#include "aio/i2s_preconditions.hpp"
#include "aio/pcm_frame.hpp"
#include "core/power_epoch.hpp"
#include "platform/gpio_pin.hpp"

namespace aio {

/// The four GPIO lines of the bus.
// uses-cert: stamp GOLD 537C-3DB3-8581-03FE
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
/// only opens the channel once others have brought the DSP up.
// uses-cert: stamp GOLD 4F83-DB82-EBA0-2595
class I2sLink {
public:
    /// The driver, the conditions and the pins outlive the link.
    // uses-cert: stamp GOLD DD93-E534-36FA-3351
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

    /// Sends frames on an open link, never waiting without end.
    [[nodiscard]] I2sResult<FrameCount> write(
        std::span<const PcmFrame> frames);

    /// Receives frames on an open link, never waiting without end.
    [[nodiscard]] I2sResult<FrameCount> read(std::span<PcmFrame> buffer);

    /// Where the link is now. Only looks: a stale channel is replaced by
    /// start().
    [[nodiscard]] I2sLinkState state() const;

private:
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
    I2sLinkState state_ = I2sLinkState::Parked;
    /// Power-up of the open channel; meaningless while not open.
    core::PowerEpoch openedIn_ = core::PowerEpoch::first();
};

}  // namespace aio
