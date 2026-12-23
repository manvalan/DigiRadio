// uses-cert: stamp-file GOLD AA38-030D-FCB9-2381
/// @file
/// The note of the restart after a failed rejection, kept in the boot guard's
/// NVS namespace and bound to the running image.
#pragma once

#include <expected>

#include "boot/reject_restart.hpp"
#include "boot_shell/esp_app_api.hpp"
#include "boot_shell/esp_nvs_api.hpp"

namespace boot_shell {

/// Keeps under its key the digest of the image restarted for a failed
/// rejection: the key is the reason, the digest tells which image.
// uses-cert: stamp GOLD 11A3-5549-8039-0B20
class NvsRejectRestartNote final : public boot::IRejectRestartNote {
public:
    /// Both seams must outlive the note.
    NvsRejectRestartNote(IEspNvsApi& nvs, const IEspAppApi& app) noexcept;

    /// Yes when the stored digest is the running image's.
    [[nodiscard]] std::expected<boot::RejectRestartMade, boot::HistoryError>
    read() const noexcept override;

    /// Stores and commits the digest of the running image.
    [[nodiscard]] std::expected<void, boot::HistoryError> record() noexcept
        override;

private:
    /// Compares the stored digest of an open session with the running one.
    [[nodiscard]] std::expected<boot::RejectRestartMade, boot::HistoryError>
    compare(NvsSessionId session) const noexcept;

    IEspNvsApi& nvs_;
    const IEspAppApi& app_;
};

}  // namespace boot_shell
