// uses-cert: stamp-file GOLD 51D7-6D93-3934-4F4A
/// @file
/// Seam over one SHA-256 computed block by block.
#pragma once

#include <cstddef>
#include <span>

#include "boot_shell/esp_values.hpp"
#include "recovery_shell/esp_recovery_flash_api.hpp"

namespace recovery_shell {

/// One digest at a time: begin, add the blocks, finish.
// uses-cert: stamp GOLD 83CF-EB54-6107-FE41
class IEspHashApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspHashApi() = default;

    /// Starts a new digest, dropping one left unfinished.
    [[nodiscard]] virtual boot_shell::EspResult<void> begin() = 0;

    /// Adds the next bytes.
    [[nodiscard]] virtual boot_shell::EspResult<void> add(
        std::span<const std::byte> data) = 0;

    /// The digest of the bytes added since begin().
    [[nodiscard]] virtual boot_shell::EspResult<DigestBytes> finish() = 0;
};

}  // namespace recovery_shell
