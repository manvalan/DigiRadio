// uses-cert: stamp-file GOLD 7442-C4C6-70B7-267F
/// @file
/// Images that read from the chosen copy.
#include "radio/switched_images.hpp"

namespace radio {

// uses-cert: stamp GOLD CEC1-0B5E-A7A8-01CD
SwitchedImage::SwitchedImage(const IImageSource& first) noexcept
    : target_(&first)
{
}

// uses-cert: stamp GOLD 7174-8158-B0C9-E203
void SwitchedImage::aim(const IImageSource& target) noexcept
{
    target_ = &target;
}

// uses-cert: stamp GOLD 03BA-F6A4-7BB7-1305
core::Size<core::bytes> SwitchedImage::size() const noexcept
{
    return target_->size();
}

// uses-cert: stamp GOLD 70C8-1124-BC2B-ECDE
RadioResult<std::size_t> SwitchedImage::read(ImageOffset offset,
                                             std::span<std::uint8_t> out) const
{
    return target_->read(offset, out);
}

// uses-cert: stamp GOLD CE7E-8D14-8C74-0AFD
core::Crc32 SwitchedImage::expectedCrc() const noexcept
{
    return target_->expectedCrc();
}

// uses-cert: stamp GOLD 4319-B548-29D2-8D16
SwitchedImages::SwitchedImages(const BootImages& first) noexcept
    : patch_(first.patch), fm_(first.fm), dab_(first.dab)
{
}

// uses-cert: stamp GOLD BD74-4996-22FA-6DCB
void SwitchedImages::aim(const BootImages& images) noexcept
{
    patch_.aim(images.patch);
    fm_.aim(images.fm);
    dab_.aim(images.dab);
}

// uses-cert: stamp GOLD ED0A-0404-3812-6B0B
BootImages SwitchedImages::images() const noexcept
{
    return BootImages{patch_, fm_, dab_};
}

}  // namespace radio
