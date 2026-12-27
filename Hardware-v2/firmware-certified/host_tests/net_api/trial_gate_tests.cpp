// uses-cert: stamp-file GOLD EA75-CDA1-74C1-CDEE
/// @file
/// Host tests of the gates of the trial routes: a write and the return to
/// the factory values need the permission of the antenna calibration,
/// TEST_GET_RSSI that of a read, and a factory that fails is reported.

#include <gtest/gtest.h>

#include "api/trial_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "trial_api_fakes.hpp"
#include "trial_api_test_constants.hpp"

namespace {

/// A gate the test sets and a port whose every operation fails.
// uses-cert: stamp GOLD 3CCE-795B-C359-DB3B
struct GateRig {
    /// The gate, which keeps the command asked.
    api_test::FakeCommandGate gate;
    /// A port that fails with a failure of the radio.
    trial_api_test::RefusingTrial trial{api::PortFailure::AnalogOff};
    /// POWER_UP and the injection.
    trial_api_test::FakeTrialBoot boot;
    /// What the endpoints use.
    api::TrialPorts ports{trial, boot, gate};
};

/// The route was refused by the gate, asked about this command.
// uses-cert: stamp GOLD 6534-C756-C084-6A6B
void expectRefused(const boot::HttpResponse& answer, const GateRig& rig,
                   commands::CommandId command)
{
    EXPECT_EQ(answer.status, boot::HttpStatus::Forbidden);
    EXPECT_EQ(rig.gate.asked, command);
}

/// A PUT of a good body.
// uses-cert: stamp GOLD 7D58-3664-1751-5EA2
boot::HttpRequest putRequest()
{
    return {boot::HttpMethod::Put, trial_api_test::kPropertyPath,
            std::string(trial_api_test::kWriteBody)};
}

}  // namespace

/// A write asks the gate of the calibration and stops at its refusal.
// uses-cert: stamp GOLD 42B1-9B69-B830-BF26
TEST(TrialGates, WriteNeedsTheCalibration)
{
    GateRig rig;
    rig.gate.answer = commands::Verdict::Denied;
    api::TrialPropertyEndpoint endpoint(rig.ports);
    expectRefused(endpoint.handle(putRequest()), rig,
                  commands::CommandId::RadioCalibrate);
}

/// The return to the factory values asks the gate of the calibration.
// uses-cert: stamp GOLD C3D3-0F33-4E41-B33C
TEST(TrialGates, FactoryNeedsTheCalibration)
{
    GateRig rig;
    rig.gate.answer = commands::Verdict::Denied;
    api::TrialFactoryEndpoint endpoint(rig.ports);
    expectRefused(endpoint.handle({boot::HttpMethod::Post,
                                   trial_api_test::kFactoryPath, {}}),
                  rig, commands::CommandId::RadioCalibrate);
}

/// TEST_GET_RSSI asks the gate of a read.
// uses-cert: stamp GOLD 4893-93A1-F022-ED93
TEST(TrialGates, TestRssiNeedsTheRead)
{
    GateRig rig;
    rig.gate.answer = commands::Verdict::Denied;
    api::TrialTestRssiEndpoint endpoint(rig.ports);
    expectRefused(endpoint.handle({boot::HttpMethod::Get,
                                   trial_api_test::kRssiPath, {}}),
                  rig, commands::CommandId::RadioRead);
}

/// A factory the radio could not carry out is not an Ok.
// uses-cert: stamp GOLD D6D5-4F60-D16C-0ACD
TEST(TrialGates, FactoryFailureIsReported)
{
    GateRig rig;
    api::TrialFactoryEndpoint endpoint(rig.ports);
    const boot::HttpResponse answer = endpoint.handle(
        {boot::HttpMethod::Post, trial_api_test::kFactoryPath, {}});
    EXPECT_NE(answer.status, boot::HttpStatus::Ok);
}

/// The signal asks the gate of a read and stops at its refusal.
// uses-cert: stamp GOLD 2BE6-B8E9-F1C0-71CE
TEST(TrialGates, SignalNeedsTheRead)
{
    GateRig rig;
    rig.gate.answer = commands::Verdict::Denied;
    api::TrialSignalEndpoint endpoint(rig.ports);
    expectRefused(endpoint.handle({boot::HttpMethod::Get,
                                   trial_api_test::kSignalPath, {}}),
                  rig, commands::CommandId::RadioRead);
}
