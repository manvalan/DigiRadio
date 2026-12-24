// uses-cert: stamp-file GOLD F3E8-BEE8-0BEE-2DE8
/// @file
/// The copy of the images that the next boot of the chip uses.
#pragma once

#include <optional>

#include "radio/boot_parts.hpp"
#include "radio/flash_reader.hpp"
#include "radio/image_source_choice.hpp"
#include "radio/radio_error.hpp"
#include "radio/store_images.hpp"
#include "radio/store_report.hpp"
#include "radio/switched_images.hpp"
#include "radio/u3_store.hpp"

namespace radio {

/// The two copies of the images. Both must outlive the choice.
// uses-cert: stamp GOLD EDC2-57A5-7EF7-58E7
struct ImageCopies {
    /// The store in the flash of the ESP32; it is never written.
    const IFlashReader& internal;
    /// The file on U3.
    const IU3Store& u3;
};

/// Chooses a copy before every boot, after the priority, and falls back
/// to the internal copy when U3 cannot be used, saying why. The images it
/// hands out read from the copy chosen last. Only for the radio task.
// uses-cert: stamp GOLD 04F3-EBD7-567C-C143
class ChosenImages final {
public:
    /// Checks the internal store once: it does not change while the
    /// firmware runs. Until the first choice the internal copy is in use.
    ChosenImages(const ImageCopies& copies, SourcePriority priority);

    /// The images point into the object: it is never copied.
    ChosenImages(const ChosenImages&) = delete;
    ChosenImages& operator=(const ChosenImages&) = delete;

    /// Chooses the copy of the next boot. U3 is read only when it may be
    /// used: with InternalFirst and a valid internal store it is not.
    [[nodiscard]] const ImagesReport& choose();

    /// After a boot that failed: when it read U3 and the failure comes
    /// from the images, the internal copy is chosen with the reason and
    /// true is returned, so that the boot is tried once more.
    [[nodiscard]] bool fallBack(RadioError failure);

    /// The images of a boot, read from the chosen copy.
    [[nodiscard]] BootImages images() const noexcept;

    /// The choice in use.
    [[nodiscard]] const ImagesReport& report() const noexcept;

private:
    /// What a look at U3 found.
    // uses-cert: stamp GOLD 9191-B6BB-454D-8E94
    struct U3Look {
        /// Why U3 cannot be used; empty when it can.
        std::optional<FallbackReason> why;
        /// Its store, when it was read.
        StoreReport store;
    };

    /// Reads the file on U3 and checks it whole.
    [[nodiscard]] U3Look lookAtU3() const;

    /// Uses the file on U3, whose header is read again.
    void useU3(const StoreReport& store);

    /// Uses the internal store, for this reason.
    void useInternal(FallbackReason why);

    StoreImages internal_;
    StoreReport internalStore_;
    const IU3Store& u3_;
    std::optional<StoreImages> u3Images_;
    SwitchedImages switched_;
    ImagesReport report_;
    SourcePriority priority_;
};

}  // namespace radio
