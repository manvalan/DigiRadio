// uses-cert: stamp-file GOLD A85D-606F-001E-E19A
/// @file
/// Keeps the record of the active sound, and tells how it went.
#pragma once

#include "boot/health_section.hpp"
#include "core/periodic.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp_ports/active_sound_store.hpp"
#include "dsp_ports/sound_records.hpp"

namespace dsp_ports {

/// The work of the services loop on the active sound, and its health part.
// uses-cert: stamp GOLD 180B-0AA3-3547-DC56
class ActiveSoundKeeper final : public core::IPeriodic,
                                public boot::IHealthSection {
public:
    /// All must outlive the keeper.
    // uses-cert: stamp GOLD 3F10-6485-6CE3-F283
    ActiveSoundKeeper(const dsp::AudioSnapshot& snapshot,
                      ActiveSoundStore& store,
                      const SoundRecords& records) noexcept
        : snapshot_(snapshot), store_(store), records_(records) {}

    /// Hands the playing sound to the record, which writes it once it has
    /// been quiet. Nothing before the DSP task published one.
    void tick(core::Instant<core::ms> now) override;

    [[nodiscard]] boot::SectionName name() const override;

    /// How the record was loaded and last written, and the worst of the
    /// records the user wrote.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const dsp::AudioSnapshot& snapshot_;
    ActiveSoundStore& store_;
    const SoundRecords& records_;
};

}  // namespace dsp_ports
