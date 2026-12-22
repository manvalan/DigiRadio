// uses-cert: stamp-file GOLD 7D47-57C1-FB62-3603
/// @file
/// Seam over the ESP-IDF calls that name the running image and hash it.
#pragma once

#include <string>

#include "boot_shell/esp_values.hpp"
#include "core/ids.hpp"

namespace boot_shell {

/// The names of the running image, as its app descriptor writes them.
// uses-cert: stamp GOLD 9821-01B3-3395-33B4
struct EspAppNames {
    /// project_name of the descriptor.
    std::string project;
    /// version of the descriptor.
    std::string version;
};

/// Reads of the running image that a release is compared with.
// uses-cert: stamp GOLD 3126-4383-0106-5342
class IEspReleaseApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspReleaseApi() = default;

    /// The names in the app descriptor.
    [[nodiscard]] virtual EspAppNames runningNames() const = 0;

    /// The ELF digest the app descriptor carries.
    [[nodiscard]] virtual core::Sha256Digest runningElfSha256() const = 0;

    /// SHA-256 of the whole image in the running partition: the same bytes
    /// as the .bin file it was written from.
    [[nodiscard]] virtual EspResult<core::Sha256Digest> runningImageSha256()
        const = 0;
};

}  // namespace boot_shell
