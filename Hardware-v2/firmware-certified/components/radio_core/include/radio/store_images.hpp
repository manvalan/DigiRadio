// uses-cert: stamp-file GOLD 9FC7-2B9C-4D73-05D7
/// @file
/// The three images of the store, as the boot of the chip takes them.
#pragma once

#include "radio/boot_parts.hpp"
#include "radio/flash_reader.hpp"
#include "radio/image_store_header.hpp"
#include "radio/store_image_source.hpp"

namespace radio {

/// Reads the store header once. With no valid header every image is empty,
/// so a boot answers ImageMissing without using the bus.
// uses-cert: stamp GOLD DC00-FB74-2A23-C681
class StoreImages final {
public:
    /// The flash must outlive the images.
    explicit StoreImages(const IFlashReader& flash);

    /// The images, which live as long as this object.
    [[nodiscard]] BootImages images() const noexcept;

private:
    StoreImages(const IFlashReader& flash,
                const RadioResult<StoreHeader>& header);

    StoreImageSource patch_;
    StoreImageSource fm_;
    StoreImageSource dab_;
};

}  // namespace radio
