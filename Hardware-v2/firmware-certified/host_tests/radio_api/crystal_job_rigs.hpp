// uses-cert: stamp-file GOLD 9B2A-9604-08DB-CED9
/// @file
/// The crystal job port and its check over a fake queue and the real data.
#pragma once

#include "../radio_core/crystal_values.hpp"
#include "../radio_core/service_fakes.hpp"
#include "crystal_job_adapter_test_constants.hpp"
#include "fake_radio_command_queue.hpp"
#include "fake_radio_time.hpp"
#include "radio/crystal_box.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/scan_box.hpp"
#include "radio_api/crystal_job_adapter.hpp"
#include "radio_api/crystal_job_proposal.hpp"

namespace radio_api_test {

/// The values a job proposes on the boot values.
constexpr radio::PowerUpParams kProposed{
    radio_test::kBootParams.bias,
    radio::CrystalFrequency::fixed(core::Frequency<core::Hz>(kProposedHz)),
    radio::CrystalTrim::fixed(kProposedCtun)};

/// The request of a crystal job, as the box is told it began.
// uses-cert: stamp GOLD 0C40-C4F7-48DD-9562
inline radio::ScanRequest crystalRequest()
{
    return {.kind = radio::ScanKind::Crystal, .band = radio::Band::Fm};
}

/// The proposal of a job measured on two stations.
// uses-cert: stamp GOLD 60C7-99C5-932D-60EF
inline radio::CrystalProposal jobProposal()
{
    return {.proposed = kProposed,
            .measured = core::Deviation<core::ppm>{kMeasuredPpm},
            .kind = radio::ProposalKind::Changes,
            .stations = radio::StationCount::Two,
            .restore = radio::RestoreOutcome::NothingToRestore};
}

/// The radio task as the port sees it: a queue that accepts and the real
/// scan data.
// uses-cert: stamp GOLD 1B37-10C2-BA35-8787
struct CrystalJobRadio {
    FakeRadioCommandQueue queue;
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
    radio_api::ScanCall scans{{queue, box, time, time}};
    radio_test::FakeAnalog analog;
};

/// The port and the check over the radio, a box and the values of a board
/// whose record is in the EEPROM.
// uses-cert: stamp GOLD 7A0A-5540-86B9-F633
struct CrystalJobRig {
    CrystalJobRadio radio;
    radio::CrystalSettings settings{radio_test::kFallbackResolved};
    radio::CrystalBox findings;
    radio_api::CrystalJobAdapter adapter{{radio.scans, radio.analog,
                                          settings, findings, radio.queue,
                                          radio.time}};
    radio_api::CrystalJobProposal check{{radio.box, settings, findings}};

    /// A job that tried two capacitors on the values in use.
    // uses-cert: stamp GOLD B5E8-3BB1-744F-ABB5
    void tried()
    {
        radio.box.begin(crystalRequest());
        findings.begin(settings.powerUp());
        findings.add({radio::CrystalTrim::fixed(kFirstTrial),
                      core::Deviation<core::ppm>{kFirstTrialPpm}});
        findings.add({radio::CrystalTrim::fixed(kSecondTrial),
                      core::Deviation<core::ppm>{kSecondTrialPpm}});
    }

    /// A job that ended with its proposal, as the outcome says.
    // uses-cert: stamp GOLD 5A5E-3036-5543-D60E
    void proposed(const radio::ScanOutcome& outcome)
    {
        tried();
        findings.propose(jobProposal());
        radio.box.finish(outcome);
    }

    /// A job that ended on the error.
    // uses-cert: stamp GOLD 6EF3-8CFE-4002-A381
    void failed(radio::XtalError error)
    {
        tried();
        findings.fail(error);
        radio.box.finish({.state = radio::ScanState::Failed});
    }

    /// The apply command of the values.
    // uses-cert: stamp GOLD C53E-5A86-D4CA-F4C6
    [[nodiscard]] static radio::command::ApplyCrystal applyOf(
        const radio::PowerUpParams& values)
    {
        return {values.bias, values.crystal, values.trim};
    }
};

}  // namespace radio_api_test
