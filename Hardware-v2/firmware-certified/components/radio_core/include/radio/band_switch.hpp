// uses-cert: stamp-file GOLD 0D3A-AE09-4957-AF4F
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
// uses-cert: stamp GOLD F37D-A4D3-0709-D684
class BandSwitch {
public:
    /// The loader and the tuners must outlive the switch; store is what the
    /// image store held when it was inspected.
    BandSwitch(BootLoader& loader,
               RadioTuners& tuners,
               const StoreReport& store) noexcept;

    /// Ok once the band runs, booting it when it does not. Without touching
    /// the chip: ImageMissing when there is no store, ImageCorrupt when the
    /// ROM patch or the image of this band cannot be loaded.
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

    /// Ok when the patch and the image of the band can be loaded.
    [[nodiscard]] RadioStatus checkStore(Band band) const noexcept;

    BootLoader& loader_;
    RadioTuners& tuners_;
    StoreReport store_;
    RadioBand asked_ = RadioBand::None;
    bool planSent_ = false;
};

}  // namespace radio
