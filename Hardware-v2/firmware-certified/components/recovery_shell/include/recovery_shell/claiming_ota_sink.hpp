// uses-cert: stamp-file GOLD AF09-1398-0934-A93E
/// @file
/// The sink of an upload, kept off the slot the installer is writing.
#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "boot/ota_sink.hpp"
#include "recovery_shell/slot_claim.hpp"

namespace recovery_shell {

/// Passes every call to the real sink and holds the slot from the begin to
/// the finish or the abort. While the installer is at work, and the slot may
/// read as empty, neither ready nor a begin lets an image in.
// uses-cert: stamp GOLD 4BE6-DA90-DC9D-5526
class ClaimingOtaSink final : public boot::IOtaSink {
public:
    /// The sink and the claim outlive this one.
    ClaimingOtaSink(boot::IOtaSink& inner, SlotClaim& claim) noexcept;

    /// RecoveryInstalling while the installer is at work.
    [[nodiscard]] std::expected<void, boot::SinkError> ready() const override;

    /// Takes the slot, then starts the image on the real sink.
    [[nodiscard]] std::expected<void, boot::SinkError> begin(
        boot::SlotNumber slot, core::Size<core::bytes> size) override;

    /// Stores the next block on the real sink.
    [[nodiscard]] std::expected<void, boot::SinkError> write(
        std::span<const std::uint8_t> block) override;

    /// Completes the image and frees the slot.
    [[nodiscard]] std::expected<void, boot::SinkError> finish() override;

    /// Gives up the image and frees the slot.
    void abort() noexcept override;

private:
    [[nodiscard]] boot::SinkError refusal() const noexcept;

    boot::IOtaSink& inner_;
    SlotClaim& claim_;
};

}  // namespace recovery_shell
