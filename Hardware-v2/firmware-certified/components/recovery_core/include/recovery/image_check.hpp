// uses-cert: stamp-file GOLD 00C4-660B-163F-7F4B
/// @file
/// The checks of a downloaded recovery image, before the flash is touched.
#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "recovery/install_refusal.hpp"
#include "recovery/recovery_entry.hpp"
#include "recovery/sha256.hpp"

namespace recovery {

/// Says whether the bytes in memory are the recovery image of an entry.
// uses-cert: stamp GOLD 5350-632F-1E0E-6E63
class ImageCheck {
public:
    /// Nothing, or the first check the bytes fail: length, digest, magic of
    /// the application, marker of a recovery image.
    [[nodiscard]] static std::expected<void, InstallRefusal> check(
        const RecoveryEntry& entry, std::span<const std::byte> image,
        const ISha256& sha);

private:
    [[nodiscard]] static std::expected<void, InstallRefusal> checkKind(
        std::span<const std::byte> image) noexcept;
    [[nodiscard]] static bool isApplication(
        std::span<const std::byte> image) noexcept;
    [[nodiscard]] static bool isRecovery(
        std::span<const std::byte> image) noexcept;
};

}  // namespace recovery
