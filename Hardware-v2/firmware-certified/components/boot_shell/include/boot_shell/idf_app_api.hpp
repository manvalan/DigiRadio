// uses-cert: stamp-file GOLD 1109-66EC-759E-101E
/// @file
/// ESP-IDF implementation of the application seam.
#pragma once

#include "boot_shell/esp_app_api.hpp"

namespace boot_shell {

/// Forwards the read of the app descriptor to ESP-IDF. Compiled for the
/// target only.
// uses-cert: stamp GOLD 4AE1-E136-4BDC-91A7
class IdfAppApi final : public IEspAppApi {
public:
    /// SHA-256 of the ELF file, as in the app descriptor.
    [[nodiscard]] core::Sha256Digest runningElfSha() const override;
};

}  // namespace boot_shell
