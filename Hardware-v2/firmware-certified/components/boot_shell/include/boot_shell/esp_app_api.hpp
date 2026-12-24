// uses-cert: stamp-file GOLD 923E-9573-8233-278C
/// @file
/// Seam over the ESP-IDF description of the running app.
#pragma once

#include "core/ids.hpp"

namespace boot_shell {

/// Reads what identifies the running app image. A read changes nothing.
// uses-cert: stamp GOLD 533B-A71F-707A-DD2A
class IEspAppApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspAppApi() = default;

    /// SHA-256 of the ELF file of the running image, as in its app
    /// descriptor. Two builds that differ have different digests.
    [[nodiscard]] virtual core::Sha256Digest runningImageDigest() const = 0;
};

}  // namespace boot_shell
