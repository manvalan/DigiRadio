// uses-cert: stamp-file GOLD EFCE-D501-8DE3-2B24
/// @file
/// Seam over the ESP-IDF description of the running app.
#pragma once

#include "core/ids.hpp"

namespace boot_shell {

/// Reads what identifies the running app image. A read changes nothing.
// uses-cert: stamp GOLD 3D9B-B7D6-B53A-F238
class IEspAppApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspAppApi() = default;

    /// SHA-256 of the ELF file of the running image, as in its app
    /// descriptor. Two builds that differ have different digests.
    [[nodiscard]] virtual core::Sha256Digest runningImageDigest() const = 0;
};

}  // namespace boot_shell
