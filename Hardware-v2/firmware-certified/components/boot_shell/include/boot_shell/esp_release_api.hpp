// uses-cert: stamp-file GOLD 517A-D102-AB2D-07F1
/// @file
/// Seam over the ESP-IDF calls that name the running image.
#pragma once

#include <string>

#include "core/ids.hpp"

namespace boot_shell {

/// The names of the running image, as its app descriptor writes them.
// uses-cert: stamp GOLD 3FDB-DE4A-80B5-0B4A
struct EspAppNames {
    /// project_name of the descriptor.
    std::string project;
    /// version of the descriptor.
    std::string version;
};

/// Reads of the running image that a release is compared with.
// uses-cert: stamp GOLD 6E7C-439A-099A-948D
class IEspReleaseApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspReleaseApi() = default;

    /// The names in the app descriptor.
    [[nodiscard]] virtual EspAppNames runningNames() const = 0;

    /// The ELF digest the app descriptor carries.
    [[nodiscard]] virtual core::Sha256Digest runningElfSha256() const = 0;
};

}  // namespace boot_shell
