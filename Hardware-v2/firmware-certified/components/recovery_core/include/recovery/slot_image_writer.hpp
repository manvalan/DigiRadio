// uses-cert: stamp-file GOLD FF0F-188A-27EA-4135
/// @file
/// Writing a checked image into the slot, one operation at a time.
#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/recovery_entry.hpp"
#include "recovery/slot_flash.hpp"

namespace recovery {

/// Erases the slot block by block, writes the image from its second sector,
/// writes the first sector last and reads the slot back, byte for byte and
/// as an image. A first sector that fails to be written, or a slot that
/// reads back wrong, has that sector erased again. Until the first
/// sector is written the slot has no app descriptor and reads as empty.
///
/// The entry and the bytes, which passed ImageCheck, outlive the writer.
// uses-cert: stamp GOLD BBF0-A478-26A4-F74F
class SlotImageWriter {
public:
    /// Starts at the first erase.
    SlotImageWriter(ISlotFlash& flash, const RecoveryEntry& entry,
                    std::span<const std::byte> image) noexcept;

    /// Makes one operation and says which stage comes next; Done makes no
    /// operation any more.
    [[nodiscard]] std::expected<InstallStage, InstallRefusal> step();

private:
    using Outcome = std::expected<void, InstallRefusal>;

    [[nodiscard]] Outcome perform() const;
    [[nodiscard]] ISlotFlash::Result change() const;
    [[nodiscard]] Outcome readBack() const;
    [[nodiscard]] Outcome readBackImage() const;
    [[nodiscard]] std::span<const std::byte> bodyPiece() const noexcept;
    void advance() noexcept;
    [[nodiscard]] std::size_t headLength() const noexcept;
    void unseal() const;

    ISlotFlash* flash_;
    const RecoveryEntry* entry_;
    std::span<const std::byte> image_;
    InstallStage stage_ = InstallStage::Erasing;
    std::size_t done_ = 0;
};

}  // namespace recovery
