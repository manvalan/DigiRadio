// uses-cert: stamp-file GOLD 2EB9-D982-3C07-1A70
/// @file
/// Seam over the ESP-IDF calls on a pair of I2S channels.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "aio/i2s_link_config.hpp"
#include "audio_shell/esp_i2s_values.hpp"
#include "core/quantity.hpp"

namespace aio_shell {

/// The slave channel pair of one I2S port, one driver call per method.
// uses-cert: stamp GOLD 1C36-752D-ED26-5129
class IEspI2sChannelApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspI2sChannelApi() = default;

    /// Creates both channels at once, as slaves of the bus.
    [[nodiscard]] virtual EspResult<void> newSlaveChannel() = 0;

    /// Sets one channel to the standard Philips format of the configuration.
    [[nodiscard]] virtual EspResult<void> initStd(
        I2sDirection direction, const aio::I2sLinkConfig& config) = 0;

    /// Starts one channel.
    [[nodiscard]] virtual EspResult<void> enable(I2sDirection direction) = 0;

    /// Stops one enabled channel.
    virtual void disable(I2sDirection direction) = 0;

    /// Deletes one channel that is not enabled.
    virtual void deleteChannel(I2sDirection direction) = 0;

    /// Receives, waiting at most the timeout. Returns the bytes received.
    [[nodiscard]] virtual EspResult<std::size_t> read(
        std::span<std::int32_t> buffer, core::Delay<core::ms> timeout) = 0;

    /// Sends, waiting at most the timeout. Returns the bytes sent.
    [[nodiscard]] virtual EspResult<std::size_t> write(
        std::span<const std::int32_t> samples,
        core::Delay<core::ms> timeout) = 0;

protected:
    /// Only concrete seams are built; copying would share the channels.
    IEspI2sChannelApi() = default;
    IEspI2sChannelApi(const IEspI2sChannelApi&) = delete;
    IEspI2sChannelApi& operator=(const IEspI2sChannelApi&) = delete;
};

}  // namespace aio_shell
