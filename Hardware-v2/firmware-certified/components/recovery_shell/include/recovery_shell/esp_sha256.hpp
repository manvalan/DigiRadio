// uses-cert: stamp-file GOLD 6A4C-FE4A-5D8C-B83F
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
// uses-cert: stamp GOLD 9C27-5D8C-C5F3-F732
class EspSha256 final : public recovery::ISha256 {
public:
    /// Computes through the seam, which must outlive the hasher.
    // uses-cert: stamp GOLD FDF2-DE9B-AEE6-8BF6
    explicit EspSha256(IEspHashApi& hash) noexcept : hash_(hash) {}

    /// The digest of the bytes, or nothing when the seam fails.
    [[nodiscard]] std::optional<core::Sha256Digest> of(
        std::span<const std::byte> data) const override;

private:
    IEspHashApi& hash_;
};

}  // namespace recovery_shell
