// uses-cert: stamp-file GOLD 70FD-1113-6458-B6CB
/// @file
/// Sink of the firmware image that tells whether an update is running.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/ota_sink.hpp"
#include "boot/wifi_roaming.hpp"

namespace boot {

/// Passes every call to the real sink and keeps, from the begin to the end
/// or the abort of an image, a flag that other tasks may read at any time.
// uses-cert: stamp GOLD 1DCC-50D4-3067-217D
class OtaActivitySink final : public IOtaSink, public IOtaState {
public:
    /// Wraps the real sink, which the caller keeps alive.
    explicit OtaActivitySink(IOtaSink& inner) noexcept;

    /// Starts the image on the real sink; the update runs if it accepts.
    std::expected<void, SinkError> begin(SlotNumber slot,
                                         core::Size<core::bytes> size) override;

    /// Stores the next block on the real sink.
    std::expected<void, SinkError> write(
        std::span<const std::uint8_t> block) override;

    /// Completes the image on the real sink; the update is over.
    std::expected<void, SinkError> finish() override;

    /// Gives up the image on the real sink; the update is over.
    void abort() noexcept override;

    /// True from the accepted begin until the finish or the abort.
    [[nodiscard]] bool inProgress() const override;

private:
    IOtaSink& inner_;
    std::atomic<bool> running_{false};
};

}  // namespace boot
