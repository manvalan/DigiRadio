// uses-cert: stamp-file GOLD 3169-227C-4744-9F62
/// @file
/// State machine that opens and parks the ESP32 I2S link.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "aio/i2s_api.hpp"
#include "aio/i2s_error.hpp"
#include "aio/i2s_link_config.hpp"
#include "aio/i2s_preconditions.hpp"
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
};

/// The ESP32 side of the audio bus. It never powers the analog section: it
/// only opens the channel once others have brought the DSP up.
// uses-cert: stamp GOLD 5CD5-9243-AE68-4AFC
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

    /// Opens the channel when the option and the DSP allow it. An open link
    /// is not opened again.
    [[nodiscard]] I2sStatus start();

    /// Closes the channel, if any, and floats the four pins.
    [[nodiscard]] I2sStatus stop();

    /// Sends samples on an open link, never waiting without end.
    [[nodiscard]] I2sResult<std::size_t> write(
        std::span<const std::int32_t> samples);

    /// Receives samples on an open link, never waiting without end.
    [[nodiscard]] I2sResult<std::size_t> read(
        std::span<std::int32_t> buffer);

    /// Where the link is now.
    // uses-cert: stamp GOLD 00F8-3CEA-8C29-3C72
    [[nodiscard]] I2sLinkState state() const noexcept { return state_; }

private:
    /// Leaves the bus because the board option is off.
    [[nodiscard]] I2sStatus disable();

    /// Closes the channel if there is one.
    void closeIfOpen();

    /// Floats the four pins, going on past failures.
    [[nodiscard]] I2sStatus parkPins();

    /// Asks the driver for the channel.
    [[nodiscard]] I2sStatus openChannel();

    II2sApi& api_;
    const II2sPreconditions& conditions_;
    I2sPins pins_;
    I2sLinkConfig config_;
    I2sLinkState state_ = I2sLinkState::Parked;
};

}  // namespace aio
