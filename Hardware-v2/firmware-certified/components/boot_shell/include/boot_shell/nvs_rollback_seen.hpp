// uses-cert: stamp-file GOLD 3005-F80D-992A-C5EE
/// @file
/// The last rolled back image dealt with, in the boot guard's NVS namespace.
#pragma once

#include <expected>

#include "boot/rollback_note.hpp"
#include "boot_shell/esp_nvs_api.hpp"

namespace boot_shell {

/// Keeps under its key the digest of that image.
// uses-cert: stamp GOLD 7A46-38CC-B3B8-EFE4
class NvsRollbackSeen final : public boot::IRollbackSeen {
public:
    /// The seam must outlive this.
    explicit NvsRollbackSeen(IEspNvsApi& nvs) noexcept;

    /// Yes when the stored digest is this one.
    [[nodiscard]] std::expected<boot::RollbackNoted, boot::HistoryError> read(
        const core::Sha256Digest& image) const noexcept override;

    /// Stores and commits the digest.
    [[nodiscard]] std::expected<void, boot::HistoryError> record(
        const core::Sha256Digest& image) noexcept override;

private:
    IEspNvsApi& nvs_;
};

}  // namespace boot_shell
