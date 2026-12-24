// uses-cert: stamp-file GOLD B555-71EE-22A1-1F15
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
// uses-cert: stamp GOLD 2E68-3D66-4300-FBF1
EspResult<void> statusOf(esp_err_t code) noexcept
{
    if (code != ESP_OK) {
        return std::unexpected(static_cast<EspCode>(code));
    }
    return {};
}

/// Bytes that a transfer moved, or the code that the driver returned.
// uses-cert: stamp GOLD 98F1-00E5-B7CC-4CB7
EspResult<core::Size<core::bytes>> movedOf(
    esp_err_t code, std::size_t bytes) noexcept
{
    if (code != ESP_OK) {
        return std::unexpected(static_cast<EspCode>(code));
    }
    return core::Size<core::bytes>{static_cast<core::bytes::Rep>(bytes)};
}

/// The number of the line as the driver names it.
// uses-cert: stamp GOLD 3BB7-C5BB-12EE-AB99
gpio_num_t lineOf(core::GpioNumber pin) noexcept
{
    return static_cast<gpio_num_t>(pin.value());
}

/// The timeout as the driver counts it, in milliseconds.
// uses-cert: stamp GOLD BBC3-0A2A-14D9-B9DE
std::uint32_t idfTimeoutOf(core::Delay<core::ms> timeout) noexcept
{
    return static_cast<std::uint32_t>(timeout.value());
}

/// The four lines of the bus, none inverted.
// uses-cert: stamp GOLD C849-ABB1-D892-2D2A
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
// uses-cert: stamp GOLD FD2F-92B1-EA42-71E7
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

// uses-cert: stamp GOLD ED83-FD10-897C-7D36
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

// uses-cert: stamp GOLD F263-F064-91BB-EB5D
EspResult<void> IdfI2sChannelApi::initStd(
    I2sDirection direction, const aio::I2sLinkConfig& config)
{
    const i2s_std_config_t standard = stdConfigOf(config);
    return statusOf(
        i2s_channel_init_std_mode(handleOf(direction), &standard));
}

// uses-cert: stamp GOLD 5624-21FD-274C-F2B5
EspResult<void> IdfI2sChannelApi::enable(I2sDirection direction)
{
    return statusOf(i2s_channel_enable(handleOf(direction)));
}

// uses-cert: stamp GOLD E32C-D30F-F007-9C8F
void IdfI2sChannelApi::disable(I2sDirection direction)
{
    // A teardown step: there is nothing to do when the driver refuses.
    static_cast<void>(i2s_channel_disable(handleOf(direction)));
}

// uses-cert: stamp GOLD 83EF-CE31-46D7-6898
void IdfI2sChannelApi::deleteChannel(I2sDirection direction)
{
    i2s_chan_handle_t& handle = handleOf(direction);
    static_cast<void>(i2s_del_channel(handle));
    handle = nullptr;
}

// uses-cert: stamp GOLD 6D90-DE9C-4814-1D38
EspResult<core::Size<core::bytes>> IdfI2sChannelApi::read(
    std::span<aio::PcmFrame> buffer, core::Delay<core::ms> timeout)
{
    std::size_t received = 0;
    const esp_err_t code = i2s_channel_read(
        receive_, buffer.data(), buffer.size_bytes(), &received,
        idfTimeoutOf(timeout));
    return movedOf(code, received);
}

// uses-cert: stamp GOLD D44D-3531-B1E0-895C
EspResult<core::Size<core::bytes>> IdfI2sChannelApi::write(
    std::span<const aio::PcmFrame> frames, core::Delay<core::ms> timeout)
{
    std::size_t sent = 0;
    const esp_err_t code = i2s_channel_write(
        transmit_, frames.data(), frames.size_bytes(), &sent,
        idfTimeoutOf(timeout));
    return movedOf(code, sent);
}

// uses-cert: stamp GOLD 8219-C66A-5E0B-4AC5
i2s_chan_handle_t& IdfI2sChannelApi::handleOf(I2sDirection direction)
{
    return direction == I2sDirection::Transmit ? transmit_ : receive_;
}

}  // namespace aio_shell
