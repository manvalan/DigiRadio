// uses-cert: stamp-file GOLD 0710-45E8-AADE-96A9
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

// uses-cert: stamp GOLD E888-ABC6-931C-C5E2
ISlotFlash::Result eraseFirstSector(ISlotFlash& flash)
{
    return flash.erase(SlotOffset{boot::byteSize(0)},
                       EraseChunk{kSectorBytes});
}

// uses-cert: stamp GOLD 81E3-5F19-7C01-92B7
SlotImageWriter::SlotImageWriter(ISlotFlash& flash,
                                 const SlotImage& image) noexcept
    : flash_(&flash), image_(image)
{
}

// uses-cert: stamp GOLD 0BB7-9D8F-4EE9-5A0C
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

// uses-cert: stamp GOLD 1F7C-2530-2BC6-D19D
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

// uses-cert: stamp GOLD AAF4-10CF-8CF7-9404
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

// uses-cert: stamp GOLD EC5B-B7EE-FD5F-8BC5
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

// uses-cert: stamp GOLD C67F-033D-0FC9-BA81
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

// uses-cert: stamp GOLD A77C-6E0E-5739-FD2D
std::span<const std::byte> SlotImageWriter::bodyPiece() const noexcept
{
    return image_.bytes.subspan(done_,
                          std::min(kChunkLength, image_.bytes.size() - done_));
}

// uses-cert: stamp GOLD 69AD-F228-813B-58E1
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

// uses-cert: stamp GOLD EE4C-EF0C-66AC-DFF1
std::size_t SlotImageWriter::headLength() const noexcept
{
    return std::min(static_cast<std::size_t>(kSectorBytes.value()),
                    image_.bytes.size());
}

// uses-cert: stamp GOLD DF62-A423-664C-DA76
void SlotImageWriter::unseal() const
{
    if (stage_ == InstallStage::Sealing || stage_ == InstallStage::Checking) {
        // The failure being reported stands, whatever this erase answers.
        static_cast<void>(eraseFirstSector(*flash_));
    }
}

}  // namespace recovery
