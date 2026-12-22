// uses-cert: stamp-file GOLD 8A4F-6E7C-AED3-3F63
/// @file
/// ESP-IDF implementation of the release seam. Compiled for the target only.
#pragma once

#include "boot_shell/esp_release_api.hpp"

namespace boot_shell {

/// Forwards to the app descriptor and to the partition of the running image.
// uses-cert: stamp GOLD 09B1-782A-6D00-74FE
class IdfReleaseApi final : public IEspReleaseApi {
public:
    /// The names in the app descriptor.
    [[nodiscard]] EspAppNames runningNames() const override;

    /// SHA-256 of the whole image in the running partition.
    [[nodiscard]] EspResult<core::Sha256Digest> runningImageSha256()
        const override;
};

}  // namespace boot_shell
