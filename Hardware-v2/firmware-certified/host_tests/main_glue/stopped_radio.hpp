// uses-cert: stamp-file GOLD 397C-FCC4-4C6E-EB7E
/// @file
/// The radio of the app past its start, its own DSP task stopped, so that a
/// test answers the commands of a profile request itself.
#pragma once

#include <thread>

#include "dsp_ports/dsp_ports_test_constants.hpp"
#include "main_glue/app_contract_rig.hpp"

namespace app_test {

/// The stopped radio and the profiles a test asks of it.
// uses-cert: stamp GOLD 56D8-60B0-3E55-88BB
struct StoppedRadio {
    /// Starts the radio and stops its DSP task.
    // uses-cert: stamp GOLD B671-9CE9-E6CA-9AED
    StoppedRadio()
    {
        radio.run(glue_test::kManyRounds);
        radio.chip.thread.request_stop();
        radio.chip.thread.join();
    }

    /// The profile shown with one band changed, ending on this source.
    // uses-cert: stamp GOLD 521B-7F6D-B5FA-5FAE
    api::AudioProfileView asking(api::AudioSource source)
    {
        api::AudioProfileView profile = radio.ports.audio.profile().value();
        profile.eq.at(dsp_ports::test::kChangedBand).gainDb =
            dsp_ports::test::kOtherGainDb;
        profile.source = source;
        return profile;
    }

    /// Publishes the band of the profile as the chip's.
    // uses-cert: stamp GOLD 55E2-5153-4A08-E809
    void comeIntoForce(const api::AudioProfileView& profile)
    {
        const auto& band = profile.eq.at(dsp_ports::test::kChangedBand);
        dsp::DspSnapshot status = radio.chip.bench.snapshot.latest();
        status.sound.eq.at(dsp_ports::test::kChangedBand) =
            *dsp::EqBandSetting::make(band.centerHz, band.q, band.gainDb);
        radio.chip.bench.snapshot.publish(status);
    }

    /// The board, its NVS included.
    glue_test::Board board;
    /// The radio over it, as the app reaches it.
    AppRadio radio{board};
};

}  // namespace app_test
