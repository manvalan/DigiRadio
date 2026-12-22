// uses-cert: stamp-file GOLD CB2D-AB12-E871-16EE
/// @file
/// ESP-IDF implementation of the app description seam.
#pragma once

#include "boot_shell/esp_app_api.hpp"

namespace boot_shell {

/// Forwards to the ESP-IDF app descriptor. Compiled for the target only.
// uses-cert: stamp GOLD DE4E-221C-81DB-74F9
class IdfAppApi final : public IEspAppApi {
public:
    /// SHA-256 of the ELF file of the running image.
    [[nodiscard]] core::Sha256Digest runningImageDigest() const override;
};

}  // namespace boot_shell
