// uses-cert: stamp-file GOLD 55C7-ACA7-EF56-7C47
/// @file
/// ESP-IDF implementation of the release seam. Compiled for the target only.
#pragma once

#include "boot_shell/esp_release_api.hpp"

namespace boot_shell {

/// Forwards to the app descriptor of the running image.
// uses-cert: stamp GOLD 34DF-4546-A94F-46AF
class IdfReleaseApi final : public IEspReleaseApi {
public:
    /// The names in the app descriptor.
    [[nodiscard]] EspAppNames runningNames() const override;

    /// The ELF digest in the app descriptor.
    [[nodiscard]] core::Sha256Digest runningElfSha256() const override;
};

}  // namespace boot_shell
