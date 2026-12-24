// uses-cert: stamp-file GOLD 011E-A082-D54D-5BD1
/// @file
/// The I2S driver of the audio link, built on the ESP-IDF channel seam.
#pragma once

#include <span>

#include "aio/i2s_api.hpp"
#include "aio/pcm_frame.hpp"
#include "audio_shell/esp_i2s_channel_api.hpp"
#include "core/quantity.hpp"

namespace aio_shell {

/// Owns the slave channel pair: it exists and runs as a whole, or not at all.
// uses-cert: stamp GOLD EFF4-C268-464E-6BF4
class EspI2sLink final : public aio::II2sApi {
public:
    /// The seam must outlive the link.
    // uses-cert: stamp GOLD 7A64-5B85-F25C-26AD
    explicit EspI2sLink(IEspI2sChannelApi& api) noexcept : api_{api} {}

    /// Creates, sets up and enables both channels. Fails when already open.
    [[nodiscard]] aio::I2sStatus open(
        const aio::I2sLinkConfig& config) override;

    /// Disables and deletes both channels, if they exist.
    void close() override;

    /// Sends frames, waiting at most the timeout. Returns how many left.
    [[nodiscard]] aio::I2sResult<aio::FrameCount> write(
        std::span<const aio::PcmFrame> frames,
        core::Delay<core::ms> timeout) override;

    /// Receives frames, waiting at most the timeout. Returns how many came.
    [[nodiscard]] aio::I2sResult<aio::FrameCount> read(
        std::span<aio::PcmFrame> buffer,
        core::Delay<core::ms> timeout) override;

private:
    /// Sets up both created channels and starts them.
    [[nodiscard]] EspResult<void> setUp(const aio::I2sLinkConfig& config);

    /// Starts both channels, or leaves both stopped.
    [[nodiscard]] EspResult<void> enableBoth();

    /// Deletes both channels.
    void deleteBoth();

    IEspI2sChannelApi& api_;
    bool open_ = false;
};

}  // namespace aio_shell
