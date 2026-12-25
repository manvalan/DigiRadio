// uses-cert: stamp-file GOLD 8E2A-AB6C-2A14-977A
/// @file
/// Images that read from the chosen copy.
#include "radio/switched_images.hpp"

namespace radio {

// uses-cert: stamp GOLD 7BE5-95D3-5AFE-9579
SwitchedImage::SwitchedImage(const IImageSource& first) noexcept
    : target_(&first)
{
}

// uses-cert: stamp GOLD 703B-A28B-ABD6-467B
void SwitchedImage::aim(const IImageSource& target) noexcept
{
    target_ = &target;
}

// uses-cert: stamp GOLD 60EB-02AE-B148-9656
core::Size<core::bytes> SwitchedImage::size() const noexcept
{
    return target_->size();
}

// uses-cert: stamp GOLD E87B-5FBB-97D2-3233
RadioResult<std::size_t> SwitchedImage::read(ImageOffset offset,
                                             std::span<std::uint8_t> out) const
{
    return target_->read(offset, out);
}

// uses-cert: stamp GOLD E3BD-C657-9261-60BA
core::Crc32 SwitchedImage::expectedCrc() const noexcept
{
    return target_->expectedCrc();
}

// uses-cert: stamp GOLD 27FF-E3B5-99D1-AA6F
SwitchedImages::SwitchedImages(const BootImages& first) noexcept
    : patch_(first.patch), fm_(first.fm), dab_(first.dab)
{
}

// uses-cert: stamp GOLD AFC6-7E37-7B65-19BB
void SwitchedImages::aim(const BootImages& images) noexcept
{
    patch_.aim(images.patch);
    fm_.aim(images.fm);
    dab_.aim(images.dab);
}

// uses-cert: stamp GOLD 2C39-B79E-9B38-F2A1
BootImages SwitchedImages::images() const noexcept
{
    return BootImages{patch_, fm_, dab_};
}

}  // namespace radio
