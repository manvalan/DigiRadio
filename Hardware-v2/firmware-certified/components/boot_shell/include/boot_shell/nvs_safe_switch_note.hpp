// uses-cert: stamp-file GOLD 4042-EC10-DBE6-0B32
/// @file
/// The note of the last switch to the safe image, kept in the boot guard's
/// NVS namespace.
#pragma once

#include <expected>
#include <optional>

#include "boot/safe_switch.hpp"
#include "boot_shell/esp_nvs_api.hpp"

namespace boot_shell {

/// Keeps one byte, the reason of the last switch. It belongs to no image:
/// the image that reads it after an update sees it too. Nothing erases it.
// uses-cert: stamp GOLD F686-F321-689D-3619
class NvsSafeSwitchNote final : public boot::ISafeSwitchNote {
public:
    /// The seam must outlive the note.
    explicit NvsSafeSwitchNote(IEspNvsApi& nvs) noexcept;

    /// The stored reason. A missing namespace or key is nothing noted; a
    /// byte that names no reason, or of another length, is a read failure.
    [[nodiscard]] std::expected<std::optional<boot::SafeSwitchReason>,
                                boot::HistoryError>
    read() const noexcept override;

    /// Stores and commits the reason.
    [[nodiscard]] std::expected<void, boot::HistoryError> record(
        boot::SafeSwitchReason reason) noexcept override;

private:
    IEspNvsApi& nvs_;
};

}  // namespace boot_shell
