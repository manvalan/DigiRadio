// uses-cert: stamp-file GOLD 89E5-A5EE-13AD-C92E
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
// uses-cert: stamp GOLD A3EE-74B5-65DC-A09F
class ImageCheck {
public:
    /// Nothing, or the first check the bytes fail: length, digest of the
    /// file, magic of the application, marker of a recovery image, appended
    /// digest that matches the content and is approved.
    [[nodiscard]] static std::expected<void, InstallRefusal> check(
        const RecoveryEntry& entry, std::span<const std::byte> image,
        const ISha256& sha);

private:
    [[nodiscard]] static std::expected<void, InstallRefusal> checkKind(
        std::span<const std::byte> image) noexcept;
    [[nodiscard]] static std::expected<void, InstallRefusal> checkApproval(
        const RecoveryEntry& entry, std::span<const std::byte> image,
        const ISha256& sha);
    [[nodiscard]] static bool isApplication(
        std::span<const std::byte> image) noexcept;
    [[nodiscard]] static bool isRecovery(
        std::span<const std::byte> image) noexcept;
};

}  // namespace recovery
