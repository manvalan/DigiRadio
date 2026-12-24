// uses-cert: stamp-file GOLD 8C91-BC68-23EC-158F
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

// uses-cert: stamp GOLD 6946-B528-A73D-9F6E
SlotImageWriter::SlotImageWriter(ISlotFlash& flash, const RecoveryEntry& entry,
                                 std::span<const std::byte> image) noexcept
    : flash_(&flash), entry_(&entry), image_(image)
{
}

// uses-cert: stamp GOLD EFAF-2472-F32F-07F7
std::expected<InstallStage, InstallRefusal> SlotImageWriter::step()
{
    const Outcome made = perform();
    if (!made) {
        return std::unexpected(made.error());
    }
    advance();
    return stage_;
}

// uses-cert: stamp GOLD 0A48-D953-32D7-559F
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

// uses-cert: stamp GOLD 612A-98CF-B7D5-2664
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

// uses-cert: stamp GOLD 8A74-5214-9BC1-1033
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

// uses-cert: stamp GOLD EC4F-073B-AF81-7C72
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

// uses-cert: stamp GOLD 412E-5508-0710-DF52
std::span<const std::byte> SlotImageWriter::bodyPiece() const noexcept
{
    return image_.subspan(done_,
                          std::min(kChunkLength, image_.size() - done_));
}

// uses-cert: stamp GOLD D9B6-9E42-2F20-4C44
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

// uses-cert: stamp GOLD D861-F3C1-086B-87DB
std::size_t SlotImageWriter::headLength() const noexcept
{
    return std::min(static_cast<std::size_t>(kSectorBytes.value()),
                    image_.size());
}

}  // namespace recovery
