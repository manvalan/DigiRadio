// uses-cert: stamp-file GOLD EAAD-3AD2-8CA6-9E7B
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
/// the finish or the abort. While the installer holds it, and the slot may
/// read as empty, a begin is Rejected.
// uses-cert: stamp GOLD 3E26-B9A9-1ED2-7733
class ClaimingOtaSink final : public boot::IOtaSink {
public:
    /// The sink and the claim outlive this one.
    ClaimingOtaSink(boot::IOtaSink& inner, SlotClaim& claim) noexcept;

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
    boot::IOtaSink& inner_;
    SlotClaim& claim_;
};

}  // namespace recovery_shell
