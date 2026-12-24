// uses-cert: stamp-file GOLD D4DF-D9ED-BC45-EA9D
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
// uses-cert: stamp GOLD EFC2-32F4-9A28-E98D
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
// uses-cert: stamp GOLD 4F1C-0DA3-8EA7-4D16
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
