// uses-cert: stamp-file GOLD FA5D-21A1-B399-9510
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

// uses-cert: stamp GOLD 52E0-A481-07D3-5EB8
SlotImageWriter::SlotImageWriter(ISlotFlash& flash,
                                 const SlotImage& image) noexcept
    : flash_(&flash), image_(image)
{
}

// uses-cert: stamp GOLD 86EF-AD71-2DB7-2998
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

// uses-cert: stamp GOLD 55B8-E881-79D5-85C7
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

// uses-cert: stamp GOLD CE43-E27E-EF68-A76C
ISlotFlash::Result SlotImageWriter::change() const
{
    if (stage_ == InstallStage::Erasing) {
        return flash_->erase(SlotOffset{boot::byteSize(done_)}, EraseChunk{});
    }
    if (stage_ == InstallStage::Writing) {
        return flash_->write(SlotOffset{boot::byteSize(done_)}, bodyPiece());
    }
    return flash_->write(SlotOffset{boot::byteSize(0)},
                         image_.bytes.first(headLength()));
}

// uses-cert: stamp GOLD CB67-3E2C-EA09-F8B0
SlotImageWriter::Outcome SlotImageWriter::readBack() const
{
    const auto length = ImageSize::make(boot::byteSize(image_.bytes.size()));
    if (!length) {
        return std::unexpected(InstallRefusal::BadSize);
    }
    const auto held = flash_->fileDigest(*length);
    if (!held) {
        return std::unexpected(InstallRefusal::Flash);
    }
    if (*held != image_.fileDigest) {
        return std::unexpected(InstallRefusal::Digest);
    }
    return readBackImage();
}

// uses-cert: stamp GOLD 625D-2F71-7429-41DF
SlotImageWriter::Outcome SlotImageWriter::readBackImage() const
{
    const auto held = flash_->imageDigest();
    if (!held) {
        return std::unexpected(InstallRefusal::Flash);
    }
    const auto downloaded = appendedDigestOf(image_.bytes);
    if (!downloaded || *held != downloaded->stored) {
        return std::unexpected(InstallRefusal::Digest);
    }
    return {};
}

// uses-cert: stamp GOLD 2D46-3933-832C-562A
std::span<const std::byte> SlotImageWriter::bodyPiece() const noexcept
{
    return image_.bytes.subspan(done_,
                          std::min(kChunkLength, image_.bytes.size() - done_));
}

// uses-cert: stamp GOLD 5D2F-CF63-3BD0-E52D
void SlotImageWriter::advance() noexcept
{
    if (stage_ == InstallStage::Erasing) {
        done_ += kChunkLength;
        if (done_ >= image_.bytes.size()) {
            done_ = headLength();
            stage_ = done_ < image_.bytes.size() ? InstallStage::Writing
                                           : InstallStage::Sealing;
        }
    } else if (stage_ == InstallStage::Writing) {
        done_ += bodyPiece().size();
        stage_ = done_ < image_.bytes.size() ? InstallStage::Writing
                                       : InstallStage::Sealing;
    } else if (stage_ == InstallStage::Sealing) {
        stage_ = InstallStage::Checking;
    } else {
        stage_ = InstallStage::Done;
    }
}

// uses-cert: stamp GOLD 74DD-42A6-0931-473A
std::size_t SlotImageWriter::headLength() const noexcept
{
    return std::min(static_cast<std::size_t>(kSectorBytes.value()),
                    image_.bytes.size());
}

// uses-cert: stamp GOLD CC4D-F0BC-47B8-615B
void SlotImageWriter::unseal() const
{
    if (stage_ == InstallStage::Sealing || stage_ == InstallStage::Checking) {
        // The failure being reported stands, whatever this erase answers.
        static_cast<void>(eraseFirstSector(*flash_));
    }
}

}  // namespace recovery
