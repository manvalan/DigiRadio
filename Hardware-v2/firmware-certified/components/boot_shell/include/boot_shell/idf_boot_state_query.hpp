// uses-cert: stamp-file GOLD A29A-74A8-422F-F0A5
/// @file
/// Reads the state of the running image through the OTA seam, and tells
/// only whether that image is confirmed.
#pragma once

#include "boot/boot_state_query.hpp"
#include "boot_shell/esp_image_state_api.hpp"

namespace boot_shell {

/// Maps the image state that the OTA seam reports to the boot states. Only
/// reads: it never marks, boots or aborts an image.
// uses-cert: stamp GOLD 8442-0CC5-59A4-0A2B
class IdfBootStateQuery final : public boot::IBootStateQuery {
public:
    /// Reads through the image-state seam, which must outlive the query.
    explicit IdfBootStateQuery(const IEspImageStateApi& ota) noexcept;

    /// State of the running image; a state that cannot be read is Other.
    [[nodiscard]] boot::BootImageState runningState() const noexcept override;

private:
    const IEspImageStateApi& ota_;
};

}  // namespace boot_shell
