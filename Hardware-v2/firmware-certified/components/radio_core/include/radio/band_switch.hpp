// uses-cert: stamp-file GOLD FE8D-71D3-48EE-D02F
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
// uses-cert: stamp GOLD 34C5-5353-9925-7A2C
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

    /// Like ensure(Band::Dab), then gives the chip the frequency list if
    /// this boot has not had it yet.
    [[nodiscard]] RadioStatus ensureDabPlan();

    /// Holds the chip in reset and forgets the tuners.
    [[nodiscard]] RadioStatus shutdown();

    /// Band and boot of the chip, as the health shows them.
    [[nodiscard]] RadioBoot chip() const noexcept;

private:
    /// Sends the frequency list unless this boot has it.
    [[nodiscard]] RadioStatus sendPlan();

    /// Ok when the images of the store can be loaded.
    [[nodiscard]] RadioStatus checkStore() const noexcept;

    BootLoader& loader_;
    RadioTuners& tuners_;
    StoreState store_;
    RadioBand asked_ = RadioBand::None;
    bool planSent_ = false;
};

}  // namespace radio
