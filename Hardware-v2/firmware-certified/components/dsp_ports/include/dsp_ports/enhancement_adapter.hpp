// uses-cert: stamp-file GOLD C5D5-1F28-1279-17B1
/// @file
/// Enhancement levels of the HTTP layer over the DSP task.
#pragma once

#include <expected>

#include "api/enhancement_control.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"

namespace dsp_ports {

/// Commands the two effects the chip holds: stereo is the spread and bass is
/// the dynamic bass boost, as the legacy firmware had them; the bass
/// enhancer (Super Bass) is not touched. Level 0 takes an effect out. The
/// level lives in the chip only: nothing is stored, so a new download of the
/// program brings back its own. The test tone and the factory reset are not
/// offered. It never touches the bus.
// uses-cert: stamp GOLD CF64-D9C4-7115-6AE9
class EnhancementAdapter final : public api::IEnhancementControl {
public:
    /// Both must outlive the adapter.
    // uses-cert: stamp GOLD 3EBF-B18B-095B-5841
    EnhancementAdapter(dsp::AudioMailbox& mailbox,
                       const dsp::AudioSnapshot& snapshot) noexcept
        : mailbox_(mailbox), snapshot_(snapshot) {}

    /// Sets the level on the running chip with one command and waits for it:
    /// AnalogOff, NotBooted or Unavailable, with nothing sent, as the audio
    /// profile answers them.
    [[nodiscard]] std::expected<void, api::PortFailure> setLevel(
        api::EnhanceKind kind, api::EnhanceLevel level) override;

    /// Unavailable.
    [[nodiscard]] std::expected<void, api::PortFailure> setBeep(
        api::BeepState state) override;

    /// Unavailable.
    [[nodiscard]] std::expected<void, api::PortFailure> resetProfile()
        override;

private:
    dsp::AudioMailbox& mailbox_;
    const dsp::AudioSnapshot& snapshot_;
};

}  // namespace dsp_ports
