// uses-cert: stamp-file GOLD 5154-0E00-1289-2A4C
/// @file
/// The running image of the version route, read from the chip.
#pragma once

#include <mutex>
#include <optional>

#include "api/running_image.hpp"
#include "boot/running_image.hpp"
#include "boot_shell/esp_image_state_api.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_release_api.hpp"

namespace boot_shell {

/// What the running image is read through; all outlive the adapter.
// uses-cert: stamp GOLD E271-1064-35E1-951C
struct RunningImageSources {
    /// Names and ELF digest.
    const IEspReleaseApi& release;
    /// The digest appended to the image, the one reading point of it.
    const boot::IRunningImage& appended;
    /// The slot.
    const IEspOtaApi& ota;
    /// The confirmation state.
    const IEspImageStateApi& state;
};

/// Describes the running image. The appended digest is read by the first
/// request that needs it and kept: the running image does not change while it
/// runs.
// uses-cert: stamp GOLD 04A7-2C1D-04C5-BD77
class IdfRunningImage final : public api::IRunningImage {
public:
    /// Reads through the given seams.
    // uses-cert: stamp GOLD 9451-1E7F-00AA-D494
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
