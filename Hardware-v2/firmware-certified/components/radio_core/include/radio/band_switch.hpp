// uses-cert: stamp-file GOLD EE89-AB84-9218-3DC0
/// @file
/// Keeps the chip on the band that a command needs.
#pragma once

#include "radio/band.hpp"
#include "radio/boot_loader.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_health.hpp"
#include "radio/radio_tuners.hpp"
#include "radio/store_report.hpp"

namespace radio {

/// Boots and shuts down the chip, and remembers what it was asked.
// uses-cert: stamp GOLD F77C-B683-7F93-28C7
class BandSwitch {
public:
    /// The references must outlive the switch; store is what the image
    /// store held when it was inspected.
    BandSwitch(BootLoader& loader,
               RadioTuners& tuners,
               StoreState store) noexcept;

    /// Ok once the band runs, booting it when it does not. ImageMissing or
    /// ImageCorrupt, without touching the chip, when the store is bad.
    [[nodiscard]] RadioStatus ensure(Band band);

    /// Holds the chip in reset and forgets the tuners.
    [[nodiscard]] RadioStatus shutdown();

    /// Band and boot of the chip, as the health shows them.
    [[nodiscard]] RadioBoot chip() const noexcept;

private:
    /// Ok when the images of the store can be loaded.
    [[nodiscard]] RadioStatus checkStore() const noexcept;

    BootLoader& loader_;
    RadioTuners& tuners_;
    StoreState store_;
    RadioBand asked_ = RadioBand::None;
};

}  // namespace radio
