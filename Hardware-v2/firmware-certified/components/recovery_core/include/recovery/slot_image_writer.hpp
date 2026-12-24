// uses-cert: stamp-file GOLD A476-99E5-00A1-728A
/// @file
/// Writing a checked image into the slot, one operation at a time.
#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/slot_backup.hpp"
#include "recovery/slot_flash.hpp"

namespace recovery {

/// Erases the first sector, so the slot reads as empty.
[[nodiscard]] ISlotFlash::Result eraseFirstSector(ISlotFlash& flash);

/// Erases the slot block by block, writes the image from its second sector,
/// writes the first sector last and reads the slot back, byte for byte and
/// as an image. A first sector that fails to be written, or a slot that
/// reads back wrong, has that sector erased again. Until the first
/// sector is written the slot has no app descriptor and reads as empty.
///
/// The bytes, those of a download that passed ImageCheck or of the backup of
/// the old image, outlive the writer.
// uses-cert: stamp GOLD 18F7-E49C-4CCB-BB04
class SlotImageWriter {
public:
    /// Starts at the first erase.
    SlotImageWriter(ISlotFlash& flash, const SlotImage& image) noexcept;

    /// Makes one operation and says which stage comes next; Done makes no
    /// operation any more.
    [[nodiscard]] std::expected<InstallStage, InstallRefusal> step();

    /// Erases the first sector again if the write has reached it, so the
    /// slot reads as empty; for a write that goes no further.
    void unseal() const;

private:
    using Outcome = std::expected<void, InstallRefusal>;

    [[nodiscard]] Outcome perform() const;
    [[nodiscard]] ISlotFlash::Result change() const;
    [[nodiscard]] Outcome readBack() const;
    [[nodiscard]] Outcome readBackImage() const;
    [[nodiscard]] std::span<const std::byte> bodyPiece() const noexcept;
    void advance() noexcept;
    [[nodiscard]] std::size_t headLength() const noexcept;

    ISlotFlash* flash_;
    SlotImage image_;
    InstallStage stage_ = InstallStage::Erasing;
    std::size_t done_ = 0;
};

}  // namespace recovery
