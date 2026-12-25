// uses-cert: stamp-file GOLD C11F-2C05-35E7-295A
/// @file
/// Memory, selector and restore wired as main/ wires them, over fake ports.
#pragma once

#include "compose/analog_cycle_view.hpp"
#include "compose/chosen_volume_view.hpp"
#include "compose/selector_resume.hpp"
#include "services/fake_key_value_store.hpp"
#include "services/fake_resume_board.hpp"
#include "services/source_selector_fakes.hpp"
#include "svc/playback_resume.hpp"
#include "svc/source_selector.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace compose_test {

/// The memory with the two views the selection needs of it and the supply.
// uses-cert: stamp GOLD 4320-C969-041E-3C9F
struct RememberedRig {
    /// The NVS of the services.
    station_test::FakeKeyValueStore kv;
    /// What was playing.
    svc_shell::LockedPlaybackMemory memory{kv};
    /// The ports of the selection and their log.
    svc_test::FakeBoard board;
    /// The two views the composition adds.
    compose::ChosenVolumeView chosen{memory};
    /// The supply as the restore reads it.
    compose::AnalogCycleView cycle{board.analog_};
};

/// The restore over the real selector; the analog supply starts off.
// uses-cert: stamp GOLD D4F2-DA60-DB47-12E4
struct ListeningRig : RememberedRig {
    /// Switches the supply off before anything reads it.
    // uses-cert: stamp GOLD 30BE-7A6A-4A55-005F
    ListeningRig() { board.analog_.on = false; }

    /// Tuner of the restore; its log has the stations.
    svc_test::FakeResumeBoard tuner;
    /// The real selection.
    svc::SourceSelector selector{{board.route_, board.mute_, board.analog_,
                                  board.around_, board.volume_, chosen,
                                  board.profile_},
                                 svc::AudioSource::Fm};
    /// The selection as the restore asks for it.
    compose::SelectorResume source{selector, memory};
    /// The real restore.
    svc::ResumeRamp ramp{board.volume_};
    svc::PlaybackResume resume{
        {memory, board.volume_, source, tuner, cycle, ramp}};
};

}  // namespace compose_test
