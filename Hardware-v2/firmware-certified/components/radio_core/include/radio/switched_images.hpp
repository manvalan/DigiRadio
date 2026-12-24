// uses-cert: stamp-file GOLD 9A00-0CCC-9A44-4701
/// @file
/// Images that a boot reads from whichever copy was chosen last.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/boot_parts.hpp"
#include "radio/image_source.hpp"

namespace radio {

/// One image that reads from the copy it was last aimed at.
// uses-cert: stamp GOLD 3D95-BB65-DB39-20A8
class SwitchedImage final : public IImageSource {
public:
    /// Reads from first until aimed elsewhere; first must outlive it.
    explicit SwitchedImage(const IImageSource& first) noexcept;

    /// Reads from target from now on; it must outlive the next aim.
    void aim(const IImageSource& target) noexcept;

    [[nodiscard]] core::Size<core::bytes> size() const noexcept override;
    [[nodiscard]] RadioResult<std::size_t> read(
        ImageOffset offset, std::span<std::uint8_t> out) const override;
    [[nodiscard]] core::Crc32 expectedCrc() const noexcept override;

private:
    const IImageSource* target_;
};

/// The three images of a boot, switched together.
// uses-cert: stamp GOLD 74BA-D01A-A5F3-8AFB
class SwitchedImages final {
public:
    /// Reads from first until aimed elsewhere.
    explicit SwitchedImages(const BootImages& first) noexcept;

    /// Reads from these images from now on.
    void aim(const BootImages& images) noexcept;

    /// The images, which live as long as this object.
    [[nodiscard]] BootImages images() const noexcept;

private:
    SwitchedImage patch_;
    SwitchedImage fm_;
    SwitchedImage dab_;
};

}  // namespace radio
