// uses-cert: stamp-file GOLD F244-116E-B9BB-F38F
/// @file
/// The copy of the old image of the slot, in external RAM.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "core/ids.hpp"
#include "recovery/slot_backup.hpp"
#include "recovery_shell/esp_heap_api.hpp"
#include "recovery_shell/psram_image.hpp"

namespace recovery_shell {

/// A second block of PSRAM, apart from the one of the download.
// uses-cert: stamp GOLD F894-7886-16BE-EA4D
class PsramBackup final : public recovery::ISlotBackup {
public:
    /// Takes its blocks from the seam, which must outlive the backup.
    // uses-cert: stamp GOLD 2DC8-EDB0-7B97-CE9E
    explicit PsramBackup(IEspHeapApi& heap) noexcept : block_(heap) {}

    /// Room of that size, or none when PSRAM has none.
    void reserve(std::size_t bytes) override;

    /// The block reserved last.
    [[nodiscard]] std::span<std::byte> room() const override;

    /// The room holds the file of this digest.
    void keep(const core::Sha256Digest& fileDigest) override;

    /// The file kept.
    [[nodiscard]] std::optional<recovery::SlotImage> kept() const override;

    /// Frees the block.
    void discard() override;

private:
    PsramImage block_;
    std::optional<core::Sha256Digest> digest_;
};

}  // namespace recovery_shell
