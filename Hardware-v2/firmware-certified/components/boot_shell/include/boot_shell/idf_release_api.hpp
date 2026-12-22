// uses-cert: stamp-file GOLD 6430-50E6-01AB-DD71
/// @file
/// ESP-IDF implementation of the release seam. Compiled for the target only.
#pragma once

#include "boot_shell/esp_release_api.hpp"

namespace boot_shell {

/// Forwards to the app descriptor and to the partition of the running image.
// uses-cert: stamp GOLD BB16-9321-F520-87EC
class IdfReleaseApi final : public IEspReleaseApi {
public:
    /// The names in the app descriptor.
    [[nodiscard]] EspAppNames runningNames() const override;

    /// The ELF digest in the app descriptor.
    [[nodiscard]] core::Sha256Digest runningElfSha256() const override;

    /// SHA-256 of the whole image in the running partition.
    [[nodiscard]] EspResult<core::Sha256Digest> runningImageSha256()
        const override;
};

}  // namespace boot_shell
