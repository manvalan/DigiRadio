// uses-cert: stamp-file GOLD AC6C-DBE2-72FC-34FC
/// @file
/// The download of a recovery image into external RAM.
#pragma once

#include <cstddef>
#include <expected>
#include <span>
#include <string>

#include "boot_shell/esp_site_api.hpp"
#include "core/monotonic_clock.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery_shell/psram_image.hpp"

namespace recovery_shell {

/// What the download goes through; all of it outlives the source.
// uses-cert: stamp GOLD D5C8-2FED-9425-4E19
struct ImageFetchParts {
    /// HTTPS client: certificate bundle, no redirect followed.
    boot_shell::IEspSiteApi& api;
    /// External RAM.
    IEspHeapApi& heap;
    /// Times the deadline.
    const core::IMonotonicClock& clock;
};

/// Downloads the file of an entry, whose address can only be one of the
/// release folder of the site. It reads at most the bytes the entry says,
/// and a body that is longer or shorter is a failure.
// uses-cert: stamp GOLD 638A-B127-1348-CAB6
class HttpsImageFetch final : public recovery::IImageSource {
public:
    /// Works through the parts.
    explicit HttpsImageFetch(const ImageFetchParts& parts) noexcept;

    /// Fills the buffer with the image of the entry, or frees it.
    [[nodiscard]] std::expected<void, recovery::DownloadError> fetch(
        const recovery::RecoveryEntry& entry) override;

    /// The bytes downloaded, valid until discard().
    [[nodiscard]] std::span<const std::byte> image() const override;

    /// Frees the buffer.
    void discard() override;

private:
    [[nodiscard]] bool download(const std::string& url);
    [[nodiscard]] bool answered(const std::string& url,
                                core::Instant<core::ms> deadline);
    [[nodiscard]] bool receive(core::Instant<core::ms> deadline);
    [[nodiscard]] bool ended(core::Instant<core::ms> deadline);
    [[nodiscard]] core::Delay<core::ms> wait(
        core::Instant<core::ms> deadline) const;

    boot_shell::IEspSiteApi& api_;
    const core::IMonotonicClock& clock_;
    PsramImage image_;
};

}  // namespace recovery_shell
