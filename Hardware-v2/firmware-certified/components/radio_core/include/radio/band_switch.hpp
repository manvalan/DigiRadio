// uses-cert: stamp-file GOLD 1C2C-8E07-BF38-E13F
/// @file
/// Keeps the chip on the band that a command needs.
#pragma once

#include "radio/band.hpp"
#include "radio/boot_loader.hpp"
#include "radio/chosen_images.hpp"
#include "radio/health_box.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_health.hpp"
#include "radio/radio_tuners.hpp"

namespace radio {

/// Whether the DAB plan of channels reached the chip since its boot.
enum class PlanState : std::uint8_t {
    /// Not yet.
    NotSent,
    /// Sent.
    Sent,
};

/// Boots and shuts down the chip, and remembers what it was asked.
// uses-cert: stamp GOLD BAC4-CF9E-3F5B-AD90
class BandSwitch {
public:
    /// All must outlive the switch. The box says what the image store held
    /// when it was inspected, and is told when a boot starts.
    BandSwitch(BootLoader& loader,
               RadioTuners& tuners,
               HealthBox& box,
               ChosenImages& images) noexcept;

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

    /// Boots from the chosen copy; when the images of U3 fail, boots once
    /// more from the internal copy.
    [[nodiscard]] RadioStatus bootChosen(Band band);

    BootLoader& loader_;
    RadioTuners& tuners_;
    HealthBox& box_;
    ChosenImages& images_;
    std::optional<Band> asked_{};
    PlanState plan_ = PlanState::NotSent;
};

}  // namespace radio
