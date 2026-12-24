// uses-cert: stamp-file GOLD 02E8-81BD-998C-2C81
/// @file
/// The order of the operations on the recovery slot.

#include "recovery/slot_image_writer.hpp"

#include <algorithm>

#include "boot/byte_size.hpp"
#include "recovery/app_image.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

constexpr auto kChunkLength =
    static_cast<std::size_t>(kEraseChunkBytes.value());

}  // namespace

// uses-cert: stamp GOLD FBCE-4D1E-95DC-4760
ISlotFlash::Result eraseFirstSector(ISlotFlash& flash)
{
    return flash.erase(SlotOffset{boot::byteSize(0)},
                       EraseChunk{kSectorBytes});
}

// uses-cert: stamp GOLD 3224-C92F-5A4C-58C7
SlotImageWriter::SlotImageWriter(ISlotFlash& flash, const RecoveryEntry& entry,
                                 std::span<const std::byte> image) noexcept
    : flash_(&flash), entry_(&entry), image_(image)
{
}

// uses-cert: stamp GOLD D12B-D206-E997-F2A9
std::expected<InstallStage, InstallRefusal> SlotImageWriter::step()
{
    const Outcome made = perform();
    if (!made) {
        unseal();
        return std::unexpected(made.error());
    }
    advance();
    return stage_;
}

// uses-cert: stamp GOLD 7C2B-D007-1A64-CA4E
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

// uses-cert: stamp GOLD F012-EBB0-140E-F7B0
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

// uses-cert: stamp GOLD D6C5-B358-BB89-99BB
SlotImageWriter::Outcome SlotImageWriter::readBack() const
{
    const auto held = flash_->fileDigest(entry_->size());
    if (!held) {
        return std::unexpected(InstallRefusal::Flash);
    }
    if (*held != entry_->fileDigest()) {
        return std::unexpected(InstallRefusal::Digest);
    }
    return readBackImage();
}

// uses-cert: stamp GOLD 0A95-78DB-AD2E-00EB
SlotImageWriter::Outcome SlotImageWriter::readBackImage() const
{
    const auto held = flash_->imageDigest();
    if (!held) {
        return std::unexpected(InstallRefusal::Flash);
    }
    const auto downloaded = appendedDigestOf(image_);
    if (!downloaded || *held != downloaded->stored) {
        return std::unexpected(InstallRefusal::Digest);
    }
    return {};
}

// uses-cert: stamp GOLD C5D5-C619-8657-DE8E
std::span<const std::byte> SlotImageWriter::bodyPiece() const noexcept
{
    return image_.subspan(done_,
                          std::min(kChunkLength, image_.size() - done_));
}

// uses-cert: stamp GOLD 43C0-764A-8EA1-C0A9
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

// uses-cert: stamp GOLD 0EDC-7841-FF4A-DA24
std::size_t SlotImageWriter::headLength() const noexcept
{
    return std::min(static_cast<std::size_t>(kSectorBytes.value()),
                    image_.size());
}

// uses-cert: stamp GOLD 4848-C574-4025-1FA7
void SlotImageWriter::unseal() const
{
    if (stage_ == InstallStage::Sealing || stage_ == InstallStage::Checking) {
        // The failure being reported stands, whatever this erase answers.
        static_cast<void>(eraseFirstSector(*flash_));
    }
}

}  // namespace recovery
