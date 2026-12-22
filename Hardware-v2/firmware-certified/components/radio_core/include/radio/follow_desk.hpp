// uses-cert: stamp-file GOLD EC26-F7A0-F586-BDEA
/// @file
/// The only things service following may do to the chip.
#pragma once

#include <optional>

#include "core/quantity.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_ids.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/fm_signal.hpp"
#include "radio/listening.hpp"
#include "radio/property_constants.hpp"
#include "radio/radio_desk.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// The steps of following, on the radio task only.
// uses-cert: stamp GOLD 6C46-724C-AA7D-AE5A
class FollowDesk {
public:
    /// All must outlive the desk.
    FollowDesk(RadioDesk& desk, RadioHardware& radio, IDelay& delay) noexcept;

    /// Boots FM when needed, tunes and measures.
    [[nodiscard]] RadioResult<FmSignal> probe(const FmFrequency& frequency);

    /// Measures the tuned FM channel again.
    [[nodiscard]] RadioResult<FmSignal> measure();

    /// Boots DAB when needed and sends the tune, without waiting.
    [[nodiscard]] RadioStatus startDab(DabChannel channel);

    /// One look at the tune; measures the channel once it has ended.
    [[nodiscard]] RadioResult<TuneProgress> pollDab();

    /// Reads the services of the tuned ensemble.
    [[nodiscard]] RadioStatus loadServices();

    /// Plays the audio component of a service of the loaded list.
    [[nodiscard]] RadioStatus play(DabServiceId service);

    /// Mutes or unmutes the chip; nothing to do when no band runs.
    [[nodiscard]] RadioStatus mute(AudioMute mute);

    /// Gives back what was photographed.
    [[nodiscard]] RestoreOutcome restore(const Listening& before);

    /// What is tuned now.
    [[nodiscard]] Listening listening() const noexcept;

    /// A pause that shows the task alive.
    void wait(core::Delay<core::ms> pause);

    /// The chip, for the readers of station and linking data.
    [[nodiscard]] RadioHardware& hardware() noexcept;

private:
    RadioDesk& desk_;
    RadioHardware& radio_;
    IDelay& delay_;
};

/// Ends a search that runs, giving its origin back.
template <typename Hunt>
// uses-cert: stamp GOLD 9FA6-A302-201A-7CFF
void endHunt(std::optional<Hunt>& hunt, FollowDesk& desk)
{
    if (hunt) {
        hunt->abort(desk);
        hunt.reset();
    }
}

}  // namespace radio
