// uses-cert: stamp-file GOLD 8EEC-D51E-00CC-EEB9
/// @file
/// The hasher of the installer over the hash seam.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "recovery/sha256.hpp"
#include "recovery_shell/esp_hash_api.hpp"

namespace recovery_shell {

/// SHA-256 of a block of memory, through the seam.
// uses-cert: stamp GOLD 67C6-93DA-CECA-8134
class EspSha256 final : public recovery::ISha256 {
public:
    /// Computes through the seam, which must outlive the hasher.
    // uses-cert: stamp GOLD 6C03-DD7D-99E0-7C3A
    explicit EspSha256(IEspHashApi& hash) noexcept : hash_(hash) {}

    /// The digest of the bytes, or nothing when the seam fails.
    [[nodiscard]] std::optional<core::Sha256Digest> of(
        std::span<const std::byte> data) const override;

private:
    IEspHashApi& hash_;
};

}  // namespace recovery_shell
