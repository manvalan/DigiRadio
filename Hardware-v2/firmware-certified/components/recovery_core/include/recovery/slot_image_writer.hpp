// uses-cert: stamp-file GOLD 0D70-2AEC-8EF3-C181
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
/// as an image. Until the first
/// sector is written the slot has no app descriptor and reads as empty.
///
/// The entry and the bytes, which passed ImageCheck, outlive the writer.
// uses-cert: stamp GOLD 9E0E-D223-800D-3F94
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

    ISlotFlash* flash_;
    const RecoveryEntry* entry_;
    std::span<const std::byte> image_;
    InstallStage stage_ = InstallStage::Erasing;
    std::size_t done_ = 0;
};

}  // namespace recovery
