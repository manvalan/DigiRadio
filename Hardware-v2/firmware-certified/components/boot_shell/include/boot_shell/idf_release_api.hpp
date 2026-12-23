// uses-cert: stamp-file GOLD E45B-D01A-DCAA-2A41
/// @file
/// ESP-IDF implementation of the release seam. Compiled for the target only.
#pragma once

#include "boot_shell/esp_release_api.hpp"

namespace boot_shell {

/// Forwards to the app descriptor of the running image.
// uses-cert: stamp GOLD 6553-58FA-4987-DB91
class IdfReleaseApi final : public IEspReleaseApi {
public:
    /// The names in the app descriptor.
    [[nodiscard]] EspAppNames runningNames() const override;

    /// The ELF digest in the app descriptor.
    [[nodiscard]] core::Sha256Digest runningElfSha256() const override;
};

}  // namespace boot_shell
