// uses-cert: stamp-file GOLD 903D-0B3B-47AD-292E
/// @file
/// ESP-IDF implementation of the I2S channel seam. Compiled for the target
/// only.
#pragma once

#include <span>

#include "audio_shell/esp_i2s_channel_api.hpp"
#include "core/quantity.hpp"
#include "driver/i2s_types.h"

namespace aio_shell {

/// Forwards the calls to the ESP-IDF standard mode driver of I2S port 0 and
/// keeps the two handles it creates.
// uses-cert: stamp GOLD 24D6-9888-4D78-F529
class IdfI2sChannelApi final : public IEspI2sChannelApi {
public:
    /// Creates both channels at once, as slaves of the bus.
    [[nodiscard]] EspResult<void> newSlaveChannel() override;

    /// Sets one channel to the standard Philips format of the configuration.
    [[nodiscard]] EspResult<void> initStd(
        I2sDirection direction, const aio::I2sLinkConfig& config) override;

    /// Starts one channel.
    [[nodiscard]] EspResult<void> enable(I2sDirection direction) override;

    /// Stops one enabled channel.
    void disable(I2sDirection direction) override;

    /// Deletes one channel that is not enabled.
    void deleteChannel(I2sDirection direction) override;

    /// Receives, waiting at most the timeout. Returns the bytes received.
    [[nodiscard]] EspResult<core::Size<core::bytes>> read(
        std::span<aio::PcmFrame> buffer,
        core::Delay<core::ms> timeout) override;

    /// Sends, waiting at most the timeout. Returns the bytes sent.
    [[nodiscard]] EspResult<core::Size<core::bytes>> write(
        std::span<const aio::PcmFrame> frames,
        core::Delay<core::ms> timeout) override;

private:
    /// The handle of one half of the pair.
    [[nodiscard]] i2s_chan_handle_t& handleOf(I2sDirection direction);

    i2s_chan_handle_t transmit_ = nullptr;
    i2s_chan_handle_t receive_ = nullptr;
};

}  // namespace aio_shell
