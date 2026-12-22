// uses-cert: stamp-file GOLD 0945-3254-9B71-05B6
/// @file
/// Seam over the ESP-IDF description of the running application.
#pragma once

#include "core/ids.hpp"

namespace boot_shell {

/// What the running application image says about itself.
// uses-cert: stamp GOLD 4AAC-3253-F9B5-3EAF
class IEspAppApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspAppApi() = default;

    /// SHA-256 of the ELF file of the running image: its fingerprint.
    [[nodiscard]] virtual core::Sha256Digest runningElfSha() const = 0;
};

}  // namespace boot_shell
