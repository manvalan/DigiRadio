// uses-cert: stamp-file GOLD 3439-EE8F-DC7E-C40A
/// @file
/// Seam toward the I2S driver of the chip.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "aio/i2s_error.hpp"
#include "aio/i2s_link_config.hpp"
#include "aio/pcm_frame.hpp"
#include "core/quantity.hpp"

namespace aio {

/// The I2S driver as the link uses it: one slave channel pair.
// uses-cert: stamp GOLD 74A8-FFB4-42DD-8C8A
class II2sApi {
public:
    /// Lets the concrete driver release its resources.
    virtual ~II2sApi() = default;

    /// Creates and enables the channels on the configured pins.
    [[nodiscard]] virtual I2sStatus open(const I2sLinkConfig& config) = 0;

    /// Disables and deletes the channels.
    virtual void close() = 0;

    /// Sends frames, waiting at most the timeout. Returns how many left.
    [[nodiscard]] virtual I2sResult<FrameCount> write(
        std::span<const PcmFrame> frames,
        core::Delay<core::ms> timeout) = 0;

    /// Receives frames, waiting at most the timeout. Returns how many came.
    [[nodiscard]] virtual I2sResult<FrameCount> read(
        std::span<PcmFrame> buffer, core::Delay<core::ms> timeout) = 0;

protected:
    /// Only concrete drivers are built; copying would share the channels.
    II2sApi() = default;
    II2sApi(const II2sApi&) = delete;
    II2sApi& operator=(const II2sApi&) = delete;
};

}  // namespace aio
