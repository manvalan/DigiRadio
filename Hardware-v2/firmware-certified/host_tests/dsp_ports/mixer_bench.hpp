// uses-cert: stamp-file GOLD 1534-5FF0-E433-D1BC
/// @file
/// The mixer adapter over a published status and fake services.
#pragma once

#include "dsp_ports/mixer_adapter.hpp"
#include "mixer_adapter_test_constants.hpp"

namespace dsp_ports::test {

/// A source held still, counting the holds.
// uses-cert: stamp GOLD 74A4-EA3B-08AA-A3C6
class StillSource final : public svc::ISourceHold {
public:
    /// Holds the chosen source.
    // uses-cert: stamp GOLD 1143-6203-0766-414F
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
// uses-cert: stamp GOLD 6B58-2684-817F-578F
class SavedVolume final : public svc::IPlaybackView {
public:
    /// The default state at the chosen volume.
    // uses-cert: stamp GOLD 33B6-35BB-3D0C-8DD4
    svc::PlaybackState current() const override
    {
        return *svc::PlaybackState::defaults().withVolume(
            *core::VolumeLevel::make(kChosenVolume));
    }

    /// Nothing loaded nor written.
    // uses-cert: stamp GOLD 341E-2E6A-92E5-F3FC
    svc::PlaybackStatus status() const override { return {}; }
};

/// The adapter and everything it reads.
// uses-cert: stamp GOLD CABB-796C-CD91-B5B7
struct MixerBench {
    /// Publishes a running chip.
    // uses-cert: stamp GOLD 991D-081A-0267-923B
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
    // uses-cert: stamp GOLD 491D-72B5-1912-FDA9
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
