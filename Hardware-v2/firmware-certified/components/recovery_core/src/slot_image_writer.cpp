// uses-cert: stamp-file GOLD 8CD0-51A8-1350-563E
/// @file
/// The order of the operations on the recovery slot.

#include "recovery/slot_image_writer.hpp"

#include <algorithm>

#include "boot/byte_size.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

constexpr auto kChunkLength =
    static_cast<std::size_t>(kEraseChunkBytes.value());

}  // namespace

// uses-cert: stamp GOLD B0BA-2E5B-2AA9-C0F2
SlotImageWriter::SlotImageWriter(ISlotFlash& flash, const RecoveryEntry& entry,
                                 std::span<const std::byte> image) noexcept
    : flash_(&flash), entry_(&entry), image_(image)
{
}

// uses-cert: stamp GOLD 050C-0847-A18A-1429
std::expected<InstallStage, InstallRefusal> SlotImageWriter::step()
{
    const Outcome made = perform();
    if (!made) {
        return std::unexpected(made.error());
    }
    advance();
    return stage_;
}

// uses-cert: stamp GOLD 08EB-C072-9F2D-DEE1
SlotImageWriter::Outcome SlotImageWriter::perform() const
{
    if (stage_ == InstallStage::Done) {
        return {};
    }
    if (stage_ == InstallStage::Checking) {
        return readBack();
    }
    if (!change()) {
        return std::unexpected(InstallRefusal::Flash);
    }
    return {};
}

// uses-cert: stamp GOLD E621-FADE-2263-1D70
ISlotFlash::Result SlotImageWriter::change() const
{
    if (stage_ == InstallStage::Erasing) {
        return flash_->erase(SlotOffset{boot::byteSize(done_)}, EraseChunk{});
    }
    if (stage_ == InstallStage::Writing) {
        return flash_->write(SlotOffset{boot::byteSize(done_)}, bodyPiece());
    }
    return flash_->write(SlotOffset{boot::byteSize(0)},
                         image_.first(headLength()));
}

// uses-cert: stamp GOLD E172-B089-BF71-BF5F
SlotImageWriter::Outcome SlotImageWriter::readBack() const
{
    const auto held = flash_->digest(entry_->size());
    if (!held) {
        return std::unexpected(InstallRefusal::Flash);
    }
    if (*held != entry_->fileDigest()) {
        return std::unexpected(InstallRefusal::Digest);
    }
    return {};
}

// uses-cert: stamp GOLD D381-FD4E-D1BD-F462
std::span<const std::byte> SlotImageWriter::bodyPiece() const noexcept
{
    return image_.subspan(done_,
                          std::min(kChunkLength, image_.size() - done_));
}

// uses-cert: stamp GOLD 705A-B870-9884-5A5E
void SlotImageWriter::advance() noexcept
{
    if (stage_ == InstallStage::Erasing) {
        done_ += kChunkLength;
        if (done_ >= image_.size()) {
            done_ = headLength();
            stage_ = done_ < image_.size() ? InstallStage::Writing
                                           : InstallStage::Sealing;
        }
    } else if (stage_ == InstallStage::Writing) {
        done_ += bodyPiece().size();
        stage_ = done_ < image_.size() ? InstallStage::Writing
                                       : InstallStage::Sealing;
    } else if (stage_ == InstallStage::Sealing) {
        stage_ = InstallStage::Checking;
    } else {
        stage_ = InstallStage::Done;
    }
}

// uses-cert: stamp GOLD 9372-A3FA-F354-4CC5
std::size_t SlotImageWriter::headLength() const noexcept
{
    return std::min(static_cast<std::size_t>(kSectorBytes.value()),
                    image_.size());
}

}  // namespace recovery
