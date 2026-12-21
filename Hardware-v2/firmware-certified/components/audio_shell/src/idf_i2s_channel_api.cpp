// uses-cert: stamp-file GOLD E7E8-D7C7-CCDF-A1B8
/// @file
/// ESP-IDF forwarders of the I2S channel seam. The link is a slave of the
/// codec: Philips format, 32 bit stereo slots, no MCLK line.

#include "audio_shell/idf_i2s_channel_api.hpp"

#include "aio/audio_constants.hpp"
#include "audio_shell/esp_i2s_constants.hpp"
#include "driver/i2s_std.h"

namespace aio_shell {
namespace {

static_assert(kEspOk == ESP_OK);
static_assert(kEspErrTimeout == ESP_ERR_TIMEOUT);
// The slot width below is the one that the link constants name.
static_assert(aio::kI2sSlotWidth == aio::SlotWidth::Bits32);

/// Success, or the code that the driver returned.
// uses-cert: stamp GOLD 439E-6E01-3486-4B82
EspResult<void> statusOf(esp_err_t code) noexcept
{
    if (code != ESP_OK) {
        return std::unexpected(code);
    }
    return {};
}

/// Bytes that a transfer moved, or the code that the driver returned.
// uses-cert: stamp GOLD A91A-5489-7A8A-D676
EspResult<std::size_t> movedOf(esp_err_t code, std::size_t bytes) noexcept
{
    if (code != ESP_OK) {
        return std::unexpected(code);
    }
    return bytes;
}

/// The number of the line as the driver names it.
// uses-cert: stamp GOLD 926E-C26C-B50F-020A
gpio_num_t lineOf(core::GpioNumber pin) noexcept
{
    return static_cast<gpio_num_t>(pin.value());
}

/// The timeout as the driver counts it, in milliseconds.
// uses-cert: stamp GOLD F697-AC60-9695-9C46
std::uint32_t idfTimeoutOf(core::Delay<core::ms> timeout) noexcept
{
    return static_cast<std::uint32_t>(timeout.value());
}

/// The four lines of the bus, none inverted.
// uses-cert: stamp GOLD 37E0-2BE6-D860-1FE1
i2s_std_gpio_config_t gpioOf(const aio::I2sGpioNumbers& pins) noexcept
{
    return {
        .mclk = I2S_GPIO_UNUSED,
        .bclk = lineOf(pins.bclk),
        .ws = lineOf(pins.ws),
        .dout = lineOf(pins.dout),
        .din = lineOf(pins.din),
        .invert_flags = {
            .mclk_inv = false,
            .bclk_inv = false,
            .ws_inv = false,
        },
    };
}

/// Standard mode set-up of one channel. A slave needs an internal clock of
/// eight times BCLK, which the default source cannot give: APLL can.
// uses-cert: stamp GOLD 97E4-F380-FFD2-BFFF
i2s_std_config_t stdConfigOf(const aio::I2sLinkConfig& config) noexcept
{
    i2s_std_config_t standard{
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(
            static_cast<std::uint32_t>(config.sampleRate().value())),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
            I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = gpioOf(config.pins()),
    };
    standard.clk_cfg.clk_src = I2S_CLK_SRC_APLL;
    return standard;
}

}  // namespace

// uses-cert: stamp GOLD F29A-A7DD-849A-AC82
EspResult<void> IdfI2sChannelApi::newSlaveChannel()
{
    i2s_chan_config_t channel =
        I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_SLAVE);
    // Silence, not the last buffer again, when the producer falls behind.
    channel.auto_clear_after_cb = true;
    return statusOf(i2s_new_channel(&channel, &transmit_, &receive_));
}

// uses-cert: stamp GOLD 8FFF-5942-16D7-E6C5
EspResult<void> IdfI2sChannelApi::initStd(
    I2sDirection direction, const aio::I2sLinkConfig& config)
{
    const i2s_std_config_t standard = stdConfigOf(config);
    return statusOf(
        i2s_channel_init_std_mode(handleOf(direction), &standard));
}

// uses-cert: stamp GOLD 82F5-EE3C-EA00-487A
EspResult<void> IdfI2sChannelApi::enable(I2sDirection direction)
{
    return statusOf(i2s_channel_enable(handleOf(direction)));
}

// uses-cert: stamp GOLD C745-1E0E-8C7B-1181
void IdfI2sChannelApi::disable(I2sDirection direction)
{
    // A teardown step: there is nothing to do when the driver refuses.
    static_cast<void>(i2s_channel_disable(handleOf(direction)));
}

// uses-cert: stamp GOLD 47DD-9D6E-203F-AFAF
void IdfI2sChannelApi::deleteChannel(I2sDirection direction)
{
    i2s_chan_handle_t& handle = handleOf(direction);
    static_cast<void>(i2s_del_channel(handle));
    handle = nullptr;
}

// uses-cert: stamp GOLD 3176-055D-981A-D7E4
EspResult<std::size_t> IdfI2sChannelApi::read(
    std::span<std::int32_t> buffer, core::Delay<core::ms> timeout)
{
    std::size_t received = 0;
    const esp_err_t code = i2s_channel_read(
        receive_, buffer.data(), buffer.size_bytes(), &received,
        idfTimeoutOf(timeout));
    return movedOf(code, received);
}

// uses-cert: stamp GOLD 6FBB-BBEA-C362-4CA4
EspResult<std::size_t> IdfI2sChannelApi::write(
    std::span<const std::int32_t> samples, core::Delay<core::ms> timeout)
{
    std::size_t sent = 0;
    const esp_err_t code = i2s_channel_write(
        transmit_, samples.data(), samples.size_bytes(), &sent,
        idfTimeoutOf(timeout));
    return movedOf(code, sent);
}

// uses-cert: stamp GOLD D1FC-4CAE-94EB-5CA4
i2s_chan_handle_t& IdfI2sChannelApi::handleOf(I2sDirection direction)
{
    return direction == I2sDirection::Transmit ? transmit_ : receive_;
}

}  // namespace aio_shell
