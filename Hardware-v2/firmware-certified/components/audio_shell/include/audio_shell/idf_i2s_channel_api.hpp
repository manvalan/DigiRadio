// uses-cert: stamp-file GOLD C0FA-6D4E-28E6-BEBF
/// @file
/// ESP-IDF implementation of the I2S channel seam. Compiled for the target
/// only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "audio_shell/esp_i2s_channel_api.hpp"
#include "core/quantity.hpp"
#include "driver/i2s_types.h"

namespace aio_shell {

/// Forwards the calls to the ESP-IDF standard mode driver of I2S port 0 and
/// keeps the two handles it creates.
// uses-cert: stamp GOLD 1B12-5E33-02F2-EDCD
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
    [[nodiscard]] EspResult<std::size_t> read(
        std::span<std::int32_t> buffer, core::Delay<core::ms> timeout) override;

    /// Sends, waiting at most the timeout. Returns the bytes sent.
    [[nodiscard]] EspResult<std::size_t> write(
        std::span<const std::int32_t> samples,
        core::Delay<core::ms> timeout) override;

private:
    /// The handle of one half of the pair.
    [[nodiscard]] i2s_chan_handle_t& handleOf(I2sDirection direction);

    i2s_chan_handle_t transmit_ = nullptr;
    i2s_chan_handle_t receive_ = nullptr;
};

}  // namespace aio_shell
