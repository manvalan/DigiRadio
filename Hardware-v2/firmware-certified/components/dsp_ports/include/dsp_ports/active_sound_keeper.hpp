// uses-cert: stamp-file GOLD 87A8-FD56-B527-FA0D
/// @file
/// Keeps the record of the active sound, and tells how it went.
#pragma once

#include "boot/health_section.hpp"
#include "core/periodic.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp_ports/active_sound_store.hpp"

namespace dsp_ports {

/// The work of the services loop on the active sound, and its health part.
// uses-cert: stamp GOLD 5DD7-9C52-1EAB-7FA5
class ActiveSoundKeeper final : public core::IPeriodic,
                                public boot::IHealthSection {
public:
    /// Both must outlive the keeper.
    // uses-cert: stamp GOLD 762B-5AF6-37EC-58A1
    ActiveSoundKeeper(const dsp::AudioSnapshot& snapshot,
                      ActiveSoundStore& store) noexcept
        : snapshot_(snapshot), store_(store) {}

    /// Hands the playing sound to the record, which writes it once it has
    /// been quiet. Nothing before the DSP task published one.
    void tick(core::Instant<core::ms> now) override;

    [[nodiscard]] boot::SectionName name() const override;

    /// How the record was loaded and last written.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const dsp::AudioSnapshot& snapshot_;
    ActiveSoundStore& store_;
};

}  // namespace dsp_ports
