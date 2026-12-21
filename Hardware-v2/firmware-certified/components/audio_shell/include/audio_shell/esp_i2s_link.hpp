// uses-cert: stamp-file GOLD 9635-7D36-3299-6F2B
/// @file
/// The I2S driver of the audio link, built on the ESP-IDF channel seam.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "aio/i2s_api.hpp"
#include "audio_shell/esp_i2s_channel_api.hpp"

namespace aio_shell {

/// Owns the slave channel pair: it exists and runs as a whole, or not at all.
// uses-cert: stamp GOLD 282E-642A-7B5D-CAC7
class EspI2sLink final : public aio::II2sApi {
public:
    /// The seam must outlive the link.
    // uses-cert: stamp GOLD FCB4-3B74-2499-2595
    explicit EspI2sLink(IEspI2sChannelApi& api) noexcept : api_{api} {}

    /// Creates, sets up and enables both channels. Fails when already open.
    [[nodiscard]] aio::I2sStatus open(
        const aio::I2sLinkConfig& config) override;

    /// Disables and deletes both channels, if they exist.
    void close() override;

    /// Sends samples, waiting at most the timeout. Returns how many left.
    [[nodiscard]] aio::I2sResult<std::size_t> write(
        std::span<const std::int32_t> samples,
        std::uint32_t timeoutMs) override;

    /// Receives samples, waiting at most the timeout. Returns how many came.
    [[nodiscard]] aio::I2sResult<std::size_t> read(
        std::span<std::int32_t> buffer, std::uint32_t timeoutMs) override;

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
