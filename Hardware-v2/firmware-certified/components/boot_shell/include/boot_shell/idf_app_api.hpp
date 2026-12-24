// uses-cert: stamp-file GOLD FA1B-E3E1-9E79-5FAD
/// @file
/// ESP-IDF implementation of the app description seam.
#pragma once

#include "boot_shell/esp_app_api.hpp"

namespace boot_shell {

/// Forwards to the ESP-IDF app descriptor. Compiled for the target only.
// uses-cert: stamp GOLD E125-2726-479A-3141
class IdfAppApi final : public IEspAppApi {
public:
    /// SHA-256 of the ELF file of the running image.
    [[nodiscard]] core::Sha256Digest runningImageDigest() const override;
};

}  // namespace boot_shell
