// uses-cert: stamp-file GOLD 73D2-ED05-50D9-7F9C
/// @file
/// ESP-IDF forwarders of the I2S channel seam. The link is a slave of the
/// codec: Philips format, 32 bit stereo slots, no MCLK line.

#include "audio_shell/idf_i2s_channel_api.hpp"

#include "audio_shell/esp_i2s_constants.hpp"
#include "driver/i2s_std.h"

namespace aio_shell {
namespace {

static_assert(kEspOk == ESP_OK);
static_assert(kEspErrTimeout == ESP_ERR_TIMEOUT);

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

/// The four lines of the bus, none inverted.
// uses-cert: stamp GOLD 95A0-A26B-598F-287A
i2s_std_gpio_config_t gpioOf(const aio::I2sGpioNumbers& pins) noexcept
{
    return {
        .mclk = I2S_GPIO_UNUSED,
        .bclk = static_cast<gpio_num_t>(pins.bclk),
        .ws = static_cast<gpio_num_t>(pins.ws),
        .dout = static_cast<gpio_num_t>(pins.dout),
        .din = static_cast<gpio_num_t>(pins.din),
        .invert_flags = {
            .mclk_inv = false,
            .bclk_inv = false,
            .ws_inv = false,
        },
    };
}

/// Standard mode set-up of one channel. A slave needs an internal clock of
/// eight times BCLK, which the default source cannot give: APLL can.
// uses-cert: stamp GOLD 0D14-5ABE-5F9E-E3A6
i2s_std_config_t stdConfigOf(const aio::I2sLinkConfig& config) noexcept
{
    i2s_std_config_t standard{
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(config.rateHz()),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
            I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = gpioOf(config.pins()),
    };
    standard.clk_cfg.clk_src = I2S_CLK_SRC_APLL;
    return standard;
}

}  // namespace

// uses-cert: stamp GOLD 6C65-A12D-40AD-6D72
EspResult<void> IdfI2sChannelApi::newSlaveChannel()
{
    i2s_chan_config_t channel =
        I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_SLAVE);
    // Silence, not the last buffer again, when the producer falls behind.
    channel.auto_clear_after_cb = true;
    return statusOf(i2s_new_channel(&channel, &transmit_, &receive_));
}

// uses-cert: stamp GOLD 3A14-DB06-92F1-8A91
EspResult<void> IdfI2sChannelApi::initStd(
    I2sDirection direction, const aio::I2sLinkConfig& config)
{
    const i2s_std_config_t standard = stdConfigOf(config);
    return statusOf(
        i2s_channel_init_std_mode(handleOf(direction), &standard));
}

// uses-cert: stamp GOLD 5D89-63E1-94DC-A4A9
EspResult<void> IdfI2sChannelApi::enable(I2sDirection direction)
{
    return statusOf(i2s_channel_enable(handleOf(direction)));
}

// uses-cert: stamp GOLD 712A-0CCA-C067-5DBC
void IdfI2sChannelApi::disable(I2sDirection direction)
{
    // A teardown step: there is nothing to do when the driver refuses.
    static_cast<void>(i2s_channel_disable(handleOf(direction)));
}

// uses-cert: stamp GOLD 6291-9172-FEBA-F96E
void IdfI2sChannelApi::deleteChannel(I2sDirection direction)
{
    i2s_chan_handle_t& handle = handleOf(direction);
    static_cast<void>(i2s_del_channel(handle));
    handle = nullptr;
}

// uses-cert: stamp GOLD BA4C-C496-24D4-6E1D
EspResult<std::size_t> IdfI2sChannelApi::read(
    std::span<std::int32_t> buffer, std::uint32_t timeoutMs)
{
    std::size_t received = 0;
    const esp_err_t code = i2s_channel_read(
        receive_, buffer.data(), buffer.size_bytes(), &received, timeoutMs);
    return movedOf(code, received);
}

// uses-cert: stamp GOLD BEFD-461F-F9A6-8744
EspResult<std::size_t> IdfI2sChannelApi::write(
    std::span<const std::int32_t> samples, std::uint32_t timeoutMs)
{
    std::size_t sent = 0;
    const esp_err_t code = i2s_channel_write(
        transmit_, samples.data(), samples.size_bytes(), &sent, timeoutMs);
    return movedOf(code, sent);
}

// uses-cert: stamp GOLD 95EB-553B-4F8B-60BB
i2s_chan_handle_t& IdfI2sChannelApi::handleOf(I2sDirection direction)
{
    return direction == I2sDirection::Transmit ? transmit_ : receive_;
}

}  // namespace aio_shell
