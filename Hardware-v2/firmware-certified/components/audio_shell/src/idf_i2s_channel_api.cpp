// uses-cert: stamp-file GOLD 707C-1ABA-B156-160D
/// @file
/// ESP-IDF forwarders of the I2S channel seam. The link is a slave of the
/// codec: Philips format, 32 bit stereo slots, no MCLK line.

#include "audio_shell/idf_i2s_channel_api.hpp"

#include "aio/audio_constants.hpp"
#include "audio_shell/esp_i2s_constants.hpp"
#include "driver/i2s_std.h"

namespace aio_shell {
namespace {

static_assert(static_cast<esp_err_t>(EspCode::Ok) == ESP_OK);
static_assert(static_cast<esp_err_t>(EspCode::Timeout) == ESP_ERR_TIMEOUT);
// The slot width below is the one that the link constants name.
static_assert(aio::kI2sSlotWidth == aio::SlotWidth::Bits32);

/// Success, or the code that the driver returned.
// uses-cert: stamp GOLD 1E60-8996-97BA-2A95
EspResult<void> statusOf(esp_err_t code) noexcept
{
    if (code != ESP_OK) {
        return std::unexpected(static_cast<EspCode>(code));
    }
    return {};
}

/// Bytes that a transfer moved, or the code that the driver returned.
// uses-cert: stamp GOLD 697D-A35C-A82E-610D
EspResult<core::Size<core::bytes>> movedOf(
    esp_err_t code, std::size_t bytes) noexcept
{
    if (code != ESP_OK) {
        return std::unexpected(static_cast<EspCode>(code));
    }
    return core::Size<core::bytes>{static_cast<core::bytes::Rep>(bytes)};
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

// uses-cert: stamp GOLD 2964-3FA0-54C3-3A91
EspResult<void> IdfI2sChannelApi::newSlaveChannel()
{
    i2s_chan_config_t channel =
        I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_SLAVE);
    // Silence, not the last buffer again, when the producer falls behind.
    channel.auto_clear_after_cb = true;
    channel.dma_desc_num = aio::kI2sDma.descriptors;
    channel.dma_frame_num = static_cast<std::uint32_t>(
        aio::kI2sDma.framesPerDescriptor.value());
    return statusOf(i2s_new_channel(&channel, &transmit_, &receive_));
}

// uses-cert: stamp GOLD EAAA-1DE2-871F-DE07
EspResult<void> IdfI2sChannelApi::initStd(
    I2sDirection direction, const aio::I2sLinkConfig& config)
{
    const i2s_std_config_t standard = stdConfigOf(config);
    return statusOf(
        i2s_channel_init_std_mode(handleOf(direction), &standard));
}

// uses-cert: stamp GOLD F794-EE83-613F-EF9F
EspResult<void> IdfI2sChannelApi::enable(I2sDirection direction)
{
    return statusOf(i2s_channel_enable(handleOf(direction)));
}

// uses-cert: stamp GOLD 7DBD-0C9D-E3DA-CB8E
void IdfI2sChannelApi::disable(I2sDirection direction)
{
    // A teardown step: there is nothing to do when the driver refuses.
    static_cast<void>(i2s_channel_disable(handleOf(direction)));
}

// uses-cert: stamp GOLD AFB7-E33F-BEDE-8303
void IdfI2sChannelApi::deleteChannel(I2sDirection direction)
{
    i2s_chan_handle_t& handle = handleOf(direction);
    static_cast<void>(i2s_del_channel(handle));
    handle = nullptr;
}

// uses-cert: stamp GOLD 2828-0807-4AEA-CDAB
EspResult<core::Size<core::bytes>> IdfI2sChannelApi::read(
    std::span<aio::PcmFrame> buffer, core::Delay<core::ms> timeout)
{
    std::size_t received = 0;
    const esp_err_t code = i2s_channel_read(
        receive_, buffer.data(), buffer.size_bytes(), &received,
        idfTimeoutOf(timeout));
    return movedOf(code, received);
}

// uses-cert: stamp GOLD E83C-DE3D-9558-E717
EspResult<core::Size<core::bytes>> IdfI2sChannelApi::write(
    std::span<const aio::PcmFrame> frames, core::Delay<core::ms> timeout)
{
    std::size_t sent = 0;
    const esp_err_t code = i2s_channel_write(
        transmit_, frames.data(), frames.size_bytes(), &sent,
        idfTimeoutOf(timeout));
    return movedOf(code, sent);
}

// uses-cert: stamp GOLD 2C05-B389-1C0D-D8AF
i2s_chan_handle_t& IdfI2sChannelApi::handleOf(I2sDirection direction)
{
    return direction == I2sDirection::Transmit ? transmit_ : receive_;
}

}  // namespace aio_shell
