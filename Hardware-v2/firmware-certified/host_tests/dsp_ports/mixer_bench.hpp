// uses-cert: stamp-file GOLD 951C-4C8B-478F-00B4
/// @file
/// The mixer adapter over a published status and fake services.
#pragma once

#include "dsp_ports/mixer_adapter.hpp"
#include "mixer_adapter_test_constants.hpp"

namespace dsp_ports::test {

/// A source held still, counting the holds.
// uses-cert: stamp GOLD 4DFE-B441-ED03-F2D3
class StillSource final : public svc::ISourceHold {
public:
    /// Holds the chosen source.
    // uses-cert: stamp GOLD 64D3-9E84-679E-B94C
    svc::SourceHold hold() override
    {
        return {std::unique_lock{mutex_}, current, svc::AudioSource::Fm};
    }

    /// The chosen source.
    svc::AudioSource current = svc::AudioSource::Fm;

private:
    std::mutex mutex_;
};

/// The saved playback state.
// uses-cert: stamp GOLD 24B5-8A02-1229-4936
class SavedVolume final : public svc::IPlaybackView {
public:
    /// The default state at the chosen volume.
    // uses-cert: stamp GOLD A6C9-BF85-ECA0-1168
    svc::PlaybackState current() const override
    {
        return *svc::PlaybackState::defaults().withVolume(
            *core::VolumeLevel::make(kChosenVolume));
    }

    /// Nothing loaded nor written.
    // uses-cert: stamp GOLD 5946-E847-355D-4D2C
    svc::PlaybackStatus status() const override { return {}; }
};

/// The adapter and everything it reads.
// uses-cert: stamp GOLD 323B-7CCD-5A9C-E795
struct MixerBench {
    /// Publishes a running chip.
    // uses-cert: stamp GOLD 066C-128B-1138-DA0E
    void run(const dsp::AudioSettings& audio,
             dsp::MuteState outputMute = dsp::MuteState::Passing)
    {
        const auto unity = *dsp::TrimGain::make(0);
        const auto soft = *dsp::TrimGain::make(kChipTrimDb);
        snapshot.publish({.state = dsp::DspState::Running, .audio = audio});
        snapshot.publishMixer(
            dsp::MixerChipState{{unity, soft, unity}, outputMute});
    }

    /// Publishes the usual running chip.
    // uses-cert: stamp GOLD 5E55-B5E5-66AF-CC3F
    void run()
    {
        run({kChipVolumeDb, false, dsp::SourceIndex::Radio});
    }

    /// Commands the adapter queues.
    dsp::AudioMailbox mailbox;
    /// Status it reads.
    dsp::AudioSnapshot snapshot;
    /// The chosen source.
    StillSource source;
    /// The chosen volume.
    SavedVolume saved;
    /// The adapter under test.
    MixerAdapter mixer{{mailbox, snapshot, source, saved}};
};

}  // namespace dsp_ports::test
