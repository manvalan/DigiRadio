// uses-cert: stamp-file GOLD C411-0E1A-5210-320B
/// @file
/// Takes the radio for a calibration and gives it back.
#pragma once

#include "radio/band.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/fm_signal.hpp"
#include "radio/listening.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// The tuning steps of a calibration, on the radio task only.
// uses-cert: stamp GOLD 59D1-3A1F-11C7-4F67
class RadioDesk {
public:
    /// Both must outlive the desk.
    RadioDesk(RadioHardware& radio, IDelay& delay) noexcept;

    /// What is tuned now.
    [[nodiscard]] Listening listening() const noexcept;

    /// Boots FM when needed, then tunes.
    [[nodiscard]] RadioStatus tune(const FmFrequency& frequency);

    /// Measures the tuned FM channel again.
    [[nodiscard]] RadioResult<FmSignal> measure();

    /// Holds the chip in reset, then boots the band, with the values the
    /// power-up source gives now.
    [[nodiscard]] RadioStatus restart(Band band);

    /// Gives back what was photographed; holds the chip in reset when it
    /// did not run.
    [[nodiscard]] RestoreOutcome restore(const Listening& before);

private:
    /// Boots the band of before and tunes what was tuned.
    [[nodiscard]] RadioStatus retune(const Listening& before);

    /// Tunes the DAB channel and plays the service again.
    [[nodiscard]] RadioStatus retuneDab(const Listening& before);

    /// Plays the service once the chip has its list.
    [[nodiscard]] RadioStatus replay(const DabServiceRef& service);

    RadioHardware& radio_;
    IDelay& delay_;
};

}  // namespace radio
