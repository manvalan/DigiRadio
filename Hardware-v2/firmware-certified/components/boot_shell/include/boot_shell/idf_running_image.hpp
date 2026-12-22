// uses-cert: stamp-file GOLD F84A-232D-B390-AA1D
/// @file
/// The running image of the version route, read from the chip.
#pragma once

#include <mutex>
#include <optional>

#include "api/running_image.hpp"
#include "boot_shell/esp_image_state_api.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_release_api.hpp"

namespace boot_shell {

/// What the running image is read through; all outlive the adapter.
// uses-cert: stamp GOLD AF10-45E1-57B1-B19F
struct RunningImageSources {
    /// Names and digest.
    const IEspReleaseApi& release;
    /// The slot.
    const IEspOtaApi& ota;
    /// The confirmation state.
    const IEspImageStateApi& state;
};

/// Describes the running image. The digest is computed by the first read
/// that needs it and kept: the running image does not change while it runs.
// uses-cert: stamp GOLD 6506-8B32-B134-F73A
class IdfRunningImage final : public api::IRunningImage {
public:
    /// Reads through the given seams.
    // uses-cert: stamp GOLD 91D7-873B-3310-F67C
    explicit IdfRunningImage(const RunningImageSources& sources) noexcept
        : sources_(sources)
    {
    }

    /// What runs now; Unavailable when the chip does not say it.
    [[nodiscard]] std::expected<api::RunningImageView, api::PortFailure>
    current() const override;

private:
    [[nodiscard]] std::optional<api::ImageDigest> digest() const;

    RunningImageSources sources_;
    /// Guards the digest: more than one task may ask.
    mutable std::mutex mutex_;
    mutable std::optional<api::ImageDigest> digest_;
};

}  // namespace boot_shell
