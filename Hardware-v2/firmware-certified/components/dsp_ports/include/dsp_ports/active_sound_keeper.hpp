// uses-cert: stamp-file GOLD CC85-3F43-66FC-0CEB
/// @file
/// Keeps the record of the active sound, and tells how it went.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "core/periodic.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp_ports/active_sound_store.hpp"
#include "dsp_ports/sound_records.hpp"

namespace dsp_ports {

/// The work of the services loop on the active sound, and its health part.
// uses-cert: stamp GOLD 9300-5747-F29E-9CAB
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
    /// been quiet. Nothing before the DSP task published one. After a
    /// record that could not be read, the sound first heard stands in for
    /// it and is not handed over: a record read later stays until the
    /// sound changes.
    void tick(core::Instant<core::ms> now) override;

    [[nodiscard]] boot::SectionName name() const override;

    /// How the record was loaded and last written, the worst of the records
    /// the user wrote, the input the start keeps closed, if any, and the
    /// longest time of each kind of DSP command since the start.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    /// Hands the record that sound, unless it only stands in for one.
    void offer(const dsp::ActiveSoundState& state,
               core::Instant<core::ms> now);

    const dsp::AudioSnapshot& snapshot_;
    ActiveSoundStore& store_;
    const SoundRecords& records_;
    /// The record was unreadable and nothing was handed over since.
    bool unread_ = false;
    /// The sound first heard while the record was unreadable or just after.
    std::optional<dsp::ActiveSoundState> standIn_;
};

}  // namespace dsp_ports
